#pragma once

// ============================================================================
//  ASL/Collections/Collections.h
//  Collections 门类汇总头
//
//    * Span.h               —— Span<T> / ReadOnlySpan<T>（非拥有视图）
//    * ArraySegment.h       —— ArraySegment<T>（区间视图，保留底层数组）
//    * Array.h              —— 定长数组包装（Array<T, N>）
//    * List.h               —— 动态数组（对应 List<T>，连续内存 + 2 倍扩容）
//    * ChunkedArray.h       —— 分块数组（追加不搬迁已有元素，地址稳定）
//    * CircularArray.h      —— 可增长双端环形数组（两端均摊 O(1)）
//    * ContainerBackends.h  —— BackendQueue / BackendDeque 与
//                              ChunkedQueue / CircularQueue /
//                              ChunkedDeque / CircularDeque 别名
//    * CircularBuffer.h     —— 定容环形缓冲（Boost.CircularBuffer 风格，满时覆写）
//    * StaticVector.h       —— StaticVector<T,N> / SmallVector<T,N>
//                              （Boost.Container 风格，编译期容量 / 内联 + 堆回退）
//    * DynamicBitset.h      —— DynamicBitset（Boost.DynamicBitset 风格位运算门面）
//    * FlatSet.h            —— FlatSet<T>（Boost.Container flat_set 风格有序向量集合）
//    * FlatMap.h            —— FlatMap<K,V>（Boost.Container flat_map 风格有序向量字典）
//    * LinkedList.h         —— 双向链表（对应 LinkedList<T>）
//    * ForwardLinkedList.h  —— 单向链表（节点更省、只前向遍历；InsertAfter/EraseAfter O(1)）
//    * Deque.h              —— 双端队列（分块索引，两端 O(1)）
//    * SortedDictionary.h   —— 红黑树字典（对应 SortedDictionary<K,V>）
//    * SortedSet.h          —— 红黑树集合（对应 SortedSet<T>）
//    * BTree.h              —— m 阶平衡查找树（CLRS minimum-degree t 版本，
//                              O(log_t n) 查找/插入/删除，中序升序遍历）
//    * Treap.h              —— 随机优先二叉搜索树（Seidel &amp; Aragon 1996，
//                              固定 seed PRNG，期望 O(log n)，中序升序遍历）
//    * Dictionary.h         —— 开放寻址哈希字典（对应 Dictionary<K,V>）
//    * MultiDictionary.h    —— 一键多值字典（Dictionary<K, List<V>> 门面）
//    * BidirectionalMap.h   —— 双向双射映射（两方向 O(1) 查找）
//    * FenwickTree.h        —— 树状数组（前缀和 / 单点更新 / LowerBound，O(log n)）
//    * SegmentTree.h        —— 迭代式线段树（区间和 / 最值 / gcd，点更新 O(log n)）
//    * IntervalTree.h      —— 静态中心区间树（点查全部覆盖区间，O(log n + k)）
//    * DisjointSet.h       —— 并查集（路径压缩）+ RollbackDisjointSet（快照回滚）
//    * FixedCapacityMap.h  —— 定容零分配开放寻址哈希表（栈上 / 嵌入式）
//    * GapBuffer.h         —— 间隙缓冲（光标附近编辑 O(1) 摊还；文本编辑器场景）
//    * SkipList.h           —— 跳表（有序唯一键集合，概率平衡）
//    * SortedList.h         —— 有序数组字典（对应 SortedList<TKey,TValue>）
//    * HashSet.h            —— 开放寻址哈希集合（对应 HashSet<T>）
//    * Queue.h              —— 环形缓冲队列（对应 Queue<T>）
//    * Stack.h              —— 动态数组栈（对应 Stack<T>）
//    * BitArray.h           —— 位数组（64 位字 + 位运算批量扫描）
//    * PriorityQueue.h      —— 二叉堆优先队列（对应 PriorityQueue<TElement,TPriority>）
//    * IteratorAccess.h     —— 迭代器适配辅助
//    * Implementation/      —— 键提取、开放寻址表、红黑树等内部实现
//    * Concurrent/          —— 并发集合（ConcurrentDictionary / Stack / Bag /
//                              BlockingCollection / ConcurrentQueue 别名）
//    * ObjectModel/         —— ReadOnlyCollection / ObservableCollection /
//                              KeyedCollection
//    * Immutable/           —— ImmutableArray / ImmutableList / ImmutableStack /
//                              ImmutableQueue / ImmutableDictionary /
//                              ImmutableHashSet（只读快照 + 写时复制）
//    * Frozen/              —— FrozenDictionary / FrozenSet（构建一次、只读查询）
//    * Specialized.h        —— BitVector32 / NameValueCollection /
//                              StringCollection / StringDictionary /
//                              ListDictionary / HybridDictionary /
//                              OrderedDictionary（非泛型）
//    * OrderedDictionary.h  —— OrderedDictionary<TKey,TValue>（.NET 9 泛型版）
//
//  说明
//  --------------------------------------------------------------------------
//  命名与 .NET 对齐：连续存储的线性表叫 List，链表叫 LinkedList。
//  所有容器都把分配器作为模板参数（默认 Memory::DefaultAllocator<T>），可以换成
//  PoolAllocator / StackAllocator / ArenaAllocator 等；容器只保存类型，不保存
//  分配器实例（分配器按类型提供静态入口，见 Memory/Allocator.h）。
// ============================================================================

#include "IteratorAccess.h"
#include "Span.h"
#include "ArraySegment.h"
#include "Array.h"
#include "List.h"
#include "ChunkedArray.h"
#include "CircularArray.h"
#include "ContainerBackends.h"
#include "CircularBuffer.h"
#include "StaticVector.h"
#include "DynamicBitset.h"
#include "FlatSet.h"
#include "FlatMap.h"
#include "LinkedList.h"
#include "ForwardLinkedList.h"
#include "Deque.h"
#include "SortedDictionary.h"
#include "SortedSet.h"
#include "BTree.h"
#include "Treap.h"
#include "Dictionary.h"
#include "MultiDictionary.h"
#include "BidirectionalMap.h"
#include "FenwickTree.h"
#include "SegmentTree.h"
#include "SkipList.h"
#include "SparseSet.h"
#include "IntervalTree.h"
#include "DisjointSet.h"
#include "FixedCapacityMap.h"
#include "GapBuffer.h"
#include "SortedList.h"
#include "HashSet.h"
#include "Queue.h"
#include "Stack.h"
#include "BitArray.h"
#include "PriorityQueue.h"
#include "Rope.h"
#include "SplayTree.h"
#include "CuckooFilter.h"
#include "BitMatrix.h"
#include "Concurrent/Concurrent.h"
#include "ObjectModel/ObjectModel.h"
#include "Specialized.h"
#include "OrderedDictionary.h"
#include "Frozen/Frozen.h"
#include "Immutable/Immutable.h"
#include "DoubleEndedPriorityQueue.h"
#include "BitpackedVector.h"
#include "BloomFilter.h"
#include "CountingBloomFilter.h"
#include "PackedBitset.h"
#include "IndexBinaryHeap.h"
#include "RadixTree.h"
#include "PersistentSegmentTree.h"
#include "SqrtDecomposition.h"
#include "LinkedHashMap.h"
#include "PersistentUnionFind.h"
#include "WaveletMatrix.h"
#include "SparseTable2D.h"
#include "Fenwick2D.h"
#include "MinMaxStack.h"
#include "MinMaxQueue.h"
#include "LeftistHeap.h"
#include "RobinHoodHash.h"
#include "RadixHeap.h"
#include "PairingHeap.h"
#include "DaryHeap.h"
#include "EwahBitmap.h"
#include "SkewHeap.h"
#include "BucketQueue.h"
#include "PersistentStack.h"
#include "BitSet2D.h"
#include "PersistentTrie.h"
#include "PersistentVector.h"
#include "RollbackUnionFind.h"
#include "RankSelectBitvector.h"
#include "RandomAccessList.h"

// ---- 合并自 Collections/BinaryHeap.h ----
// ============================================================================
//  ASL/Collections/BinaryHeap.h
//  连续数组二叉堆快速路径：O(n) 建堆、上浮/下沉、原地堆排序
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  优先队列、Top-K 与事件调度器的核心是堆操作。若先用容器逐个插入建堆，
//  需要 O(n log n) 次比较与搬运；本文件直接对连续数组做自底向上下沉的
//  O(n) 堆化，并提供无分配 Push/Pop、Top 与原地堆排序。比较器约定
//  comp(a, b) 表示 a 的优先级低于 b（小于返回 true），堆顶为最大元素。
// ============================================================================

#include "../Core/Types.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>基于连续数组的二叉堆算法集合。</summary>
    class BinaryHeap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinaryHeap() = delete;

        /// <summary>自底向上原地堆化，复杂度 O(n)。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">连续数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">comp(a,b) 为 true 表示 a 优先级低于 b。</param>
        template <typename T, typename TComparison>
        static void Heapify(T* data, SizeType count, TComparison comparison)
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDown(data, start - 1, count, comparison);
            }
        }

        /// <summary>向已堆化数组追加一个元素并保持堆性质。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">堆数组（调用后 count 增加 1）。</param>
        /// <param name="count">当前元素个数，成功时自增。</param>
        /// <param name="capacity">数组容量上限。</param>
        /// <param name="value">待插入元素（按移动写入）。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>容量允许并插入成功返回 true；已满或 data 为空返回 false。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool Push(T* data, SizeType& count, SizeType capacity,
                                        T&& value, TComparison comparison)
        {
            if (data == nullptr || count >= capacity) { return false; }
            SizeType index = count;
            data[index] = std::move(value);
            ++count;
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (!comparison(data[parent], data[index])) { break; }
                Swap(data[parent], data[index]);
                index = parent;
            }
            return true;
        }

        /// <summary>弹出堆顶元素并保持堆性质。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">堆数组。</param>
        /// <param name="count">当前元素个数，成功时自减。</param>
        /// <param name="out">成功时写入堆顶元素；空堆保持不变。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>非空并弹出成功返回 true；空堆返回 false。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool Pop(T* data, SizeType& count, T& out,
                                       TComparison comparison)
        {
            if (data == nullptr || count == 0) { return false; }
            out = std::move(data[0]);
            --count;
            if (count > 0)
            {
                data[0] = std::move(data[count]);
                SiftDown(data, 0, count, comparison);
            }
            return true;
        }

        /// <summary>读取堆顶元素引用。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="data">堆数组（非空）。</param>
        /// <returns>堆顶元素的常量引用。</returns>
        template <typename T>
        [[nodiscard]] static const T& Top(const T* data) noexcept
        {
            return data[0];
        }

        /// <summary>检查数组是否满足堆性质。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>满足堆性质返回 true（0/1 个元素恒为 true）。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool IsHeap(const T* data, SizeType count,
                                          TComparison comparison)
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType child = 1; child < count; ++child)
            {
                const SizeType parent = (child - 1) / 2;
                if (comparison(data[parent], data[child])) { return false; }
            }
            return true;
        }

        /// <summary>原地堆排序：按比较器升序（comp 语义）排列整个数组。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">严格弱序比较器。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void Sort(T* data, SizeType count, TComparison comparison)
        {
            if (data == nullptr || count < 2) { return; }
            Heapify(data, count, comparison);
            for (SizeType end = count; end > 1; --end)
            {
                Swap(data[0], data[end - 1]);
                SiftDown(data, 0, end - 1, comparison);
            }
        }

    private:
        template <typename T>
        static void Swap(T& a, T& b)
        {
            T temp = std::move(a);
            a = std::move(b);
            b = std::move(temp);
        }

        template <typename T, typename TComparison>
        static void SiftDown(T* data, SizeType start, SizeType count,
                              TComparison comparison)
        {
            SizeType root = start;
            for (;;)
            {
                const SizeType left = root * 2 + 1;
                if (left >= count) { return; }
                SizeType best = left;
                const SizeType right = left + 1;
                if (right < count && comparison(data[left], data[right]))
                {
                    best = right;
                }
                if (!comparison(data[root], data[best])) { return; }
                Swap(data[root], data[best]);
                root = best;
            }
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/BitBlit.h ----
// ============================================================================
//  ASL/Collections/BitBlit.h
//  原始 UInt64 位图批量运算：字对齐 And/Or/Xor/AndNot、区间填充与位统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  位图交集/并集、范围置位与首个置位查找在索引、布隆过滤与 roaring 位图里
//  都是高频操作。逐位 Get/Set 会把一次 64 位掩码访问放大成 64 次分支；
//  本文件直接按 UInt64 字批量处理，中段整字用掩码或 memset 一次完成，
//  仅首尾两个字做部分掩码，并保证尾字未使用位保持为 0。
// ============================================================================

#include "../Core/Types.h"

#include <cstring>

namespace ASL::Collections
{
    /// <summary>字对齐批量位运算快速路径。</summary>
    class BitBlit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitBlit() = delete;

        /// <summary>每个 UInt64 字的位数。</summary>
        static constexpr SizeType BitsPerWord = 64;

        /// <summary>计算覆盖 bitCount 位所需的 UInt64 字数。</summary>
        /// <param name="bitCount">位数。</param>
        /// <returns>字数；0 位返回 0。</returns>
        [[nodiscard]] static SizeType WordsFor(SizeType bitCount) noexcept
        {
            return (bitCount + BitsPerWord - 1) / BitsPerWord;
        }

        /// <summary>计算最后一个字中有效位的掩码。</summary>
        /// <param name="bitCount">位数。</param>
        /// <returns>尾字有效位掩码（位数为 64 的倍数时返回 ~0ull）。</returns>
        [[nodiscard]] static UInt64 TailMask(SizeType bitCount) noexcept
        {
            const SizeType remainder = bitCount % BitsPerWord;
            return remainder == 0 ? ~0ull : ((1ull << remainder) - 1ull);
        }

        /// <summary>原地按位与（dst &amp;= src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void AndInto(UInt64* dst, const UInt64* src,
                            SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] &= src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>原地按位或（dst |= src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void OrInto(UInt64* dst, const UInt64* src,
                           SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] |= src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>原地按位异或（dst ^= src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void XorInto(UInt64* dst, const UInt64* src,
                            SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] ^= src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>原地按位清除（dst &amp;= ~src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void AndNotInto(UInt64* dst, const UInt64* src,
                               SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] &= ~src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>把指定位区间统一置 1 或清 0（支持任意非对齐起点与长度）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">总有效位数。</param>
        /// <param name="start">区间起点（含）。</param>
        /// <param name="length">区间长度。</param>
        /// <param name="value">true 置位，false 清除。</param>
        static void SetRange(UInt64* words, SizeType bitCount,
                             SizeType start, SizeType length,
                             bool value) noexcept
        {
            if (words == nullptr || length == 0 || start >= bitCount) { return; }
            if (length > bitCount - start) { length = bitCount - start; }
            const SizeType end = start + length;
            const SizeType firstWord = start / BitsPerWord;
            const SizeType lastWord = (end - 1) / BitsPerWord;
            UInt64 firstMask = ~0ull << (start % BitsPerWord);
            UInt64 lastMask = (end % BitsPerWord == 0)
                                  ? ~0ull : ((1ull << (end % BitsPerWord)) - 1ull);
            if (firstWord == lastWord)
            {
                const UInt64 mask = firstMask & lastMask;
                if (value) { words[firstWord] |= mask; }
                else { words[firstWord] &= ~mask; }
                return;
            }
            if (value)
            {
                words[firstWord] |= firstMask;
                if (lastWord > firstWord + 1)
                {
                    std::memset(words + firstWord + 1, 0xFF,
                                (lastWord - firstWord - 1) * sizeof(UInt64));
                }
                words[lastWord] |= lastMask;
            }
            else
            {
                words[firstWord] &= ~firstMask;
                if (lastWord > firstWord + 1)
                {
                    std::memset(words + firstWord + 1, 0,
                                (lastWord - firstWord - 1) * sizeof(UInt64));
                }
                words[lastWord] &= ~lastMask;
            }
            words[WordsFor(bitCount) - 1] &= TailMask(bitCount);
        }

        /// <summary>统计有效位中置位（1）的个数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <returns>置位总数；空位图返回 0。</returns>
        [[nodiscard]] static SizeType CountSetBits(const UInt64* words,
                                                   SizeType bitCount) noexcept
        {
            if (words == nullptr || bitCount == 0) { return 0; }
            const SizeType fullWords = bitCount / BitsPerWord;
            SizeType count = 0;
            for (SizeType i = 0; i < fullWords; ++i)
            {
                count += static_cast<SizeType>(PopCount(words[i]));
            }
            const SizeType tail = bitCount % BitsPerWord;
            if (tail != 0)
            {
                count += static_cast<SizeType>(PopCount(words[fullWords] & TailMask(bitCount)));
            }
            return count;
        }

        /// <summary>查找第一个置位位的下标。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <returns>首个置位下标；没有置位返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstSet(const UInt64* words,
                                                   SizeType bitCount) noexcept
        {
            if (words == nullptr || bitCount == 0) { return InvalidIndex; }
            const SizeType wordsCount = WordsFor(bitCount);
            for (SizeType i = 0; i < wordsCount; ++i)
            {
                const SizeType remaining = bitCount - i * BitsPerWord;
                const UInt64 mask = remaining >= BitsPerWord
                                        ? ~0ull : ((1ull << remaining) - 1ull);
                UInt64 word = words[i] & mask;
                if (word == 0) { continue; }
                return i * BitsPerWord + static_cast<SizeType>(CountTrailingZeros(word));
            }
            return InvalidIndex;
        }

    private:
        static int PopCount(UInt64 value) noexcept
        {
#if defined(__GNUC__) || defined(__clang__)
            return BitOperations::PopCount(value);
#else
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<int>((value * 0x0101010101010101ull) >> 56);
#endif
        }

        static int CountTrailingZeros(UInt64 value) noexcept
        {
#if defined(__GNUC__) || defined(__clang__)
            return BitOperations::CountTrailingZeros(value);
#else
            int index = 0;
            while ((value & 1ull) == 0) { value >>= 1; ++index; }
            return index;
#endif
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/BitFieldOps.h ----
// ============================================================================
//  ASL/Collections/BitFieldOps.h
//  跨字位域提取与写入：1..64 位任意位偏移，最多跨两个 UInt64 字
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  紧凑位打包（协议头、磁盘格式、位图索引）常把 1..64 位字段放在任意
//  位偏移，字段可能跨越 UInt64 字边界。逐位读取或写入会带来多次循环与
//  分支；本文件先定位起始字与位内偏移，单字内一次移位加掩码，跨字时
//  合并低字高位段与高字低位段，并在越界时返回 false 且不修改存储。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>UInt64 字数组上的跨字位域读写工具。</summary>
    class BitFieldOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitFieldOps() = delete;

        /// <summary>从位数组提取指定偏移与宽度的无符号字段。</summary>
        /// <param name="words">位数组（每字 64 位，小端位编号）。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitOffset">字段起始位偏移。</param>
        /// <param name="width">字段宽度，范围 1..64。</param>
        /// <param name="output">成功时写入低位对齐的字段值，失败保持不变。</param>
        /// <returns>字数组范围足够返回 true；宽度非法或越界返回 false。</returns>
        [[nodiscard]] static bool TryExtract(const UInt64* words,
                                              SizeType wordCount,
                                              SizeType bitOffset,
                                              UInt32 width,
                                              UInt64& output) noexcept
        {
            if (words == nullptr || width == 0 || width > 64) { return false; }
            const SizeType wordIndex = bitOffset / 64;
            const UInt32 shift = static_cast<UInt32>(bitOffset % 64);
            if (wordIndex >= wordCount) { return false; }
            if (shift + width <= 64)
            {
                output = (words[wordIndex] >> shift) & LowMask(width);
                return true;
            }
            if (wordIndex + 1 >= wordCount) { return false; }
            const UInt32 lowBits = 64 - shift;
            const UInt64 low = words[wordIndex] >> shift;
            const UInt64 high = words[wordIndex + 1] & LowMask(width - lowBits);
            output = low | (high << lowBits);
            return true;
        }

        /// <summary>向位数组写入指定偏移与宽度的无符号字段（保留位域外位）。</summary>
        /// <param name="words">可写位数组。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitOffset">字段起始位偏移。</param>
        /// <param name="width">字段宽度，范围 1..64。</param>
        /// <param name="value">待写入值（仅低 width 位有效）。</param>
        /// <returns>成功写入返回 true；宽度非法或越界返回 false 且不改存储。</returns>
        [[nodiscard]] static bool TryDeposit(UInt64* words, SizeType wordCount,
                                              SizeType bitOffset, UInt32 width,
                                              UInt64 value) noexcept
        {
            if (words == nullptr || width == 0 || width > 64) { return false; }
            const SizeType wordIndex = bitOffset / 64;
            const UInt32 shift = static_cast<UInt32>(bitOffset % 64);
            if (wordIndex >= wordCount) { return false; }
            const UInt64 maskedValue = value & LowMask(width);
            if (shift + width <= 64)
            {
                const UInt64 mask = LowMask(width) << shift;
                words[wordIndex] = (words[wordIndex] & ~mask) | (maskedValue << shift);
                return true;
            }
            if (wordIndex + 1 >= wordCount) { return false; }
            const UInt32 lowBits = 64 - shift;
            const UInt64 lowMask = ~0ull << shift;
            const UInt64 highBits = width - lowBits;
            const UInt64 highMask = LowMask(highBits);
            words[wordIndex] = (words[wordIndex] & ~lowMask) |
                               ((maskedValue << shift) & lowMask);
            words[wordIndex + 1] = (words[wordIndex + 1] & ~highMask) |
                                   ((maskedValue >> lowBits) & highMask);
            return true;
        }

        /// <summary>读取单个位（0 或 1）。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>位值；越界返回 false。</returns>
        [[nodiscard]] static bool GetBit(const UInt64* words, SizeType wordCount,
                                          SizeType bitIndex,
                                          bool& output) noexcept
        {
            const SizeType wordIndex = bitIndex / 64;
            if (words == nullptr || wordIndex >= wordCount) { return false; }
            output = ((words[wordIndex] >> (bitIndex % 64)) & 1ull) != 0;
            return true;
        }

        /// <summary>设置单个位（不修改其他位）。</summary>
        /// <param name="words">可写位数组。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <param name="value">目标位值。</param>
        /// <returns>位下标越界返回 false 且不修改存储。</returns>
        [[nodiscard]] static bool SetBit(UInt64* words, SizeType wordCount,
                                          SizeType bitIndex, bool value) noexcept
        {
            const SizeType wordIndex = bitIndex / 64;
            if (words == nullptr || wordIndex >= wordCount) { return false; }
            const UInt64 mask = 1ull << (bitIndex % 64);
            if (value) { words[wordIndex] |= mask; }
            else { words[wordIndex] &= ~mask; }
            return true;
        }

    private:
        static UInt64 LowMask(UInt32 bits) noexcept
        {
            return bits >= 64 ? ~0ull : ((1ull << bits) - 1ull);
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/BitSetIter.h ----
// ============================================================================
//  ASL/Collections/BitSetIter.h
//  位图置位/清零位检索快速路径：整字跳过 + 位运算定位 + 区间计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  逐位循环检查每个位是否置位在位图稀疏时会浪费大量比较；位图迭代器与
//  空闲槽查找需要快速找到下一个置位或清零位。本文件按 64 位字整块跳过
//  全零/全一字，再用尾零计数定位首个命中位，并支持向前回退、区间计数
//  与限量收集置位下标，尾字有效位之外一律屏蔽。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Collections
{
    /// <summary>UInt64 位图的置位/清零位检索工具。</summary>
    class BitSetIter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSetIter() = delete;

        /// <summary>查找从 start 起第一个置位位。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="start">起始位下标。</param>
        /// <returns>首个置位下标；无命中返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType NextSet(const UInt64* words,
                                               SizeType bitCount,
                                               SizeType start = 0) noexcept
        {
            if (words == nullptr || start >= bitCount) { return InvalidIndex; }
            SizeType wordIndex = start / 64;
            const SizeType wordsCount = (bitCount + 63) / 64;
            UInt64 word = words[wordIndex] & (~0ull << (start % 64));
            for (;;)
            {
                const SizeType remaining = bitCount - wordIndex * 64;
                const UInt64 mask = remaining >= 64 ? ~0ull : ((1ull << remaining) - 1ull);
                word &= mask;
                if (word != 0)
                {
                    return wordIndex * 64 + static_cast<SizeType>(BitOperations::CountTrailingZeros(word));
                }
                ++wordIndex;
                if (wordIndex >= wordsCount) { return InvalidIndex; }
                word = words[wordIndex];
            }
        }

        /// <summary>查找从 start 起第一个清零位。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="start">起始位下标。</param>
        /// <returns>首个清零位下标；无命中返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType NextClear(const UInt64* words,
                                                 SizeType bitCount,
                                                 SizeType start = 0) noexcept
        {
            if (words == nullptr || start >= bitCount) { return InvalidIndex; }
            SizeType wordIndex = start / 64;
            const SizeType wordsCount = (bitCount + 63) / 64;
            UInt64 word = ~words[wordIndex] & (~0ull << (start % 64));
            for (;;)
            {
                const SizeType remaining = bitCount - wordIndex * 64;
                const UInt64 mask = remaining >= 64 ? ~0ull : ((1ull << remaining) - 1ull);
                word &= mask;
                if (word != 0)
                {
                    return wordIndex * 64 + static_cast<SizeType>(BitOperations::CountTrailingZeros(word));
                }
                ++wordIndex;
                if (wordIndex >= wordsCount) { return InvalidIndex; }
                word = ~words[wordIndex];
            }
        }

        /// <summary>查找不晚于 start 的最后一个置位位。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="start">搜索起点上界（含）；超出有效位时按末位处理。</param>
        /// <returns>最后一个置位下标；无命中返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType PrevSet(const UInt64* words,
                                               SizeType bitCount,
                                               SizeType start) noexcept
        {
            if (words == nullptr || bitCount == 0) { return InvalidIndex; }
            if (start >= bitCount) { start = bitCount - 1; }
            SizeType wordIndex = start / 64;
            const UInt64 lowMask = (~0ull >> (63 - (start % 64)));
            UInt64 word = words[wordIndex] & lowMask;
            for (;;)
            {
                if (word != 0)
                {
                    return wordIndex * 64 + static_cast<SizeType>(63 - BitOperations::CountLeadingZeros(word));
                }
                if (wordIndex == 0) { return InvalidIndex; }
                --wordIndex;
                word = words[wordIndex];
            }
        }

        /// <summary>统计半开位区间 [bitBegin, bitEnd) 内的置位个数。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="bitBegin">区间起点（含）。</param>
        /// <param name="bitEnd">区间终点（不含），超出 bitCount 时截断。</param>
        /// <returns>区间内置位个数。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt64* words,
                                                  SizeType bitCount,
                                                  SizeType bitBegin,
                                                  SizeType bitEnd) noexcept
        {
            if (words == nullptr || bitBegin >= bitCount || bitBegin >= bitEnd)
            {
                return 0;
            }
            if (bitEnd > bitCount) { bitEnd = bitCount; }
            SizeType count = 0;
            const SizeType firstWord = bitBegin / 64;
            const SizeType lastWord = (bitEnd - 1) / 64;
            for (SizeType w = firstWord; w <= lastWord; ++w)
            {
                const SizeType base = w * 64;
                const SizeType from = bitBegin > base ? bitBegin - base : 0;
                const SizeType to = (bitEnd - base < 64) ? bitEnd - base : 64;
                UInt64 mask = ~0ull << from;
                if (to < 64) { mask &= (1ull << to) - 1ull; }
                count += static_cast<SizeType>(BitOperations::PopCount(words[w] & mask));
            }
            return count;
        }

        /// <summary>收集置位下标到列表中。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="output">输出列表（调用前清空）。</param>
        /// <param name="limit">最多收集个数；0 表示不限制。</param>
        /// <returns>实际收集个数。</returns>
        static SizeType CollectSet(const UInt64* words, SizeType bitCount,
                                   List<SizeType>& output, SizeType limit = 0)
        {
            output.Clear();
            if (words == nullptr || bitCount == 0) { return 0; }
            const SizeType wordsCount = (bitCount + 63) / 64;
            SizeType found = 0;
            for (SizeType w = 0; w < wordsCount; ++w)
            {
                UInt64 word = words[w];
                const SizeType remaining = bitCount - w * 64;
                if (remaining < 64) { word &= (1ull << remaining) - 1ull; }
                while (word != 0)
                {
                    const SizeType bit = static_cast<SizeType>(BitOperations::CountTrailingZeros(word));
                    output.PushBack(w * 64 + bit);
                    ++found;
                    if (limit != 0 && found >= limit) { return found; }
                    word &= word - 1ull;
                }
            }
            return found;
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/BitSetScan.h ----
// ============================================================================
//  ASL/Collections/BitSetScan.h
//  位向量区间置位/清零/计数与下一个置位查找：整字掩码 + 逐字扫描
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  空闲块位图、去重集合与权限位域经常需要批量设置/清除连续区间、统计
//  区间内 1 的个数，以及从某位置起找下一个可用位。逐位循环在长区间上
//  开销线性增长；本文件对区间内整字直接写入全 1/全 0 掩码，边界字用
//  起止位掩码合并，查找时先屏蔽起始字再逐字跳过全零字。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>位向量区间操作与置位位扫描工具。</summary>
    class BitSetScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSetScan() = delete;

        /// <summary>计算容纳指定位数需要的 UInt64 字个数。</summary>
        /// <param name="bitCount">逻辑位数。</param>
        /// <returns>字个数；0 位返回 0。</returns>
        [[nodiscard]] static SizeType WordCount(SizeType bitCount) noexcept
        {
            return (bitCount + 63) / 64;
        }

        /// <summary>把区间内所有位置为 1（超出逻辑位数的尾部保持为 0）。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>实际置位的位数；空指针或空区间返回 0。</returns>
        [[nodiscard]] static SizeType SetRange(UInt64* words, SizeType bitCount,
                                                SizeType begin, SizeType count) noexcept
        {
            if (words == nullptr || begin >= bitCount || count == 0) { return 0; }
            if (count > bitCount - begin) { count = bitCount - begin; }
            const SizeType end = begin + count;
            const SizeType first = begin / 64;
            const SizeType last = (end - 1) / 64;
            const UInt64 firstMask = ~0ull << (begin % 64);
            const UInt64 lastMask = ((end % 64) == 0)
                                  ? ~0ull : ((1ull << (end % 64)) - 1ull);
            if (first == last)
            {
                words[first] |= firstMask & lastMask;
            }
            else
            {
                words[first] |= firstMask;
                for (SizeType w = first + 1; w < last; ++w) { words[w] = ~0ull; }
                words[last] |= lastMask;
            }
            return count;
        }

        /// <summary>把区间内所有位清零。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>实际清除的位数；空指针或空区间返回 0。</returns>
        [[nodiscard]] static SizeType ClearRange(UInt64* words, SizeType bitCount,
                                                  SizeType begin, SizeType count) noexcept
        {
            if (words == nullptr || begin >= bitCount || count == 0) { return 0; }
            if (count > bitCount - begin) { count = bitCount - begin; }
            const SizeType end = begin + count;
            const SizeType first = begin / 64;
            const SizeType last = (end - 1) / 64;
            const UInt64 firstMask = ~0ull << (begin % 64);
            const UInt64 lastMask = ((end % 64) == 0)
                                  ? ~0ull : ((1ull << (end % 64)) - 1ull);
            if (first == last)
            {
                words[first] &= ~(firstMask & lastMask);
            }
            else
            {
                words[first] &= ~firstMask;
                for (SizeType w = first + 1; w < last; ++w) { words[w] = 0; }
                words[last] &= ~lastMask;
            }
            return count;
        }

        /// <summary>统计区间内置位的个数。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>区间内 1 的个数；空指针或空区间返回 0。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt64* words, SizeType bitCount,
                                                   SizeType begin,
                                                   SizeType count) noexcept
        {
            if (words == nullptr || begin >= bitCount || count == 0) { return 0; }
            if (count > bitCount - begin) { count = bitCount - begin; }
            const SizeType end = begin + count;
            const SizeType first = begin / 64;
            const SizeType last = (end - 1) / 64;
            const UInt64 firstMask = ~0ull << (begin % 64);
            const UInt64 lastMask = ((end % 64) == 0)
                                  ? ~0ull : ((1ull << (end % 64)) - 1ull);
            SizeType total = 0;
            if (first == last)
            {
                total += PopCount(words[first] & firstMask & lastMask);
            }
            else
            {
                total += PopCount(words[first] & firstMask);
                for (SizeType w = first + 1; w < last; ++w)
                {
                    total += PopCount(words[w]);
                }
                total += PopCount(words[last] & lastMask);
            }
            return total;
        }

        /// <summary>判断区间内是否存在至少一个置位。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>存在置位返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool AnyInRange(const UInt64* words, SizeType bitCount,
                                               SizeType begin, SizeType count) noexcept
        {
            return CountRange(words, bitCount, begin, count) != 0;
        }

        /// <summary>查找从 from 起第一个置位的位置。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="from">起始位下标。</param>
        /// <returns>首个为 1 的下标；不存在返回 bitCount。</returns>
        [[nodiscard]] static SizeType NextSetBit(const UInt64* words, SizeType bitCount,
                                                   SizeType from) noexcept
        {
            return NextBit(words, bitCount, from, true);
        }

        /// <summary>查找从 from 起第一个清零的位置。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="from">起始位下标。</param>
        /// <returns>首个为 0 的下标；不存在返回 bitCount。</returns>
        [[nodiscard]] static SizeType NextClearBit(const UInt64* words, SizeType bitCount,
                                                     SizeType from) noexcept
        {
            return NextBit(words, bitCount, from, false);
        }

    private:
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            SizeType count = 0;
            while (value != 0)
            {
                value &= value - 1ull;
                ++count;
            }
            return count;
        }

        [[nodiscard]] static SizeType NextBit(const UInt64* words, SizeType bitCount,
                                               SizeType from, bool wantSet) noexcept
        {
            if (words == nullptr || from >= bitCount) { return bitCount; }
            SizeType w = from / 64;
            SizeType offset = from % 64;
            const SizeType wordCount = WordCount(bitCount);
            while (w < wordCount)
            {
                UInt64 value = words[w];
                value >>= offset;
                if (!wantSet)
                {
                    const UInt64 valid = (offset == 0)
                                       ? ~0ull : ((1ull << (64 - offset)) - 1ull);
                    value = (~value) & valid;
                }
                if (value != 0)
                {
                    SizeType bit = offset;
                    while ((value & 1ull) == 0)
                    {
                        value >>= 1;
                        ++bit;
                    }
                    const SizeType result = w * 64 + bit;
                    return result < bitCount ? result : bitCount;
                }
                offset = 0;
                ++w;
            }
            return bitCount;
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/DeadlineQueue.h ----
// ============================================================================
//  ASL/Collections/DeadlineQueue.h
//  定时器截止队列：调用方数组上的小顶二叉堆，按截止时刻出队
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  定时器、超时重试与调度器需要反复取出截止时刻最早的任务 ID。线性
//  扫描所有待触发项在任务较多时代价高；本文件在 (UInt64 deadline, UInt32 id)
//  数组上维护小顶堆，Push/Pop 均为 O(log n)，并提供过期数量统计。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>绑定外部数组的截止时刻小顶堆。</summary>
    class DeadlineQueue final
    {
    public:
        /// <summary>构造未绑定的空队列。</summary>
        DeadlineQueue() noexcept = default;

        /// <summary>绑定截止时刻与 ID 数组并清空。</summary>
        /// <param name="deadlines">UInt64 截止时刻数组。</param>
        /// <param name="ids">UInt32 任务 ID 数组。</param>
        /// <param name="capacity">容量，两数组均须至少该长度。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* deadlines, UInt32* ids,
                                  SizeType capacity) noexcept
        {
            if (deadlines == nullptr || ids == nullptr || capacity == 0)
            {
                return false;
            }
            deadlines_ = deadlines;
            ids_ = ids;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空队列计数。</summary>
        void Clear() noexcept { count_ = 0; }

        /// <summary>当前元素数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>队列容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>是否为空。</summary>
        /// <returns>计数为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count_ == 0; }

        /// <summary>是否已满。</summary>
        /// <returns>未绑定或计数等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return deadlines_ == nullptr || count_ >= capacity_;
        }

        /// <summary>入队一个定时任务。</summary>
        /// <param name="deadline">截止时刻。</param>
        /// <param name="id">任务 ID。</param>
        /// <returns>未满返回 true。</returns>
        [[nodiscard]] bool Push(UInt64 deadline, UInt32 id) noexcept
        {
            if (IsFull()) { return false; }
            SizeType index = count_++;
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (deadlines_[parent] <= deadline) { break; }
                deadlines_[index] = deadlines_[parent];
                ids_[index] = ids_[parent];
                index = parent;
            }
            deadlines_[index] = deadline;
            ids_[index] = id;
            return true;
        }

        /// <summary>读取堆顶（最早截止）任务而不出队。</summary>
        /// <param name="deadline">成功时写入截止时刻。</param>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt64& deadline, UInt32& id) const noexcept
        {
            if (count_ == 0) { return false; }
            deadline = deadlines_[0];
            id = ids_[0];
            return true;
        }

        /// <summary>弹出最早截止任务。</summary>
        /// <param name="deadline">成功时写入截止时刻。</param>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true；空队列输出不变。</returns>
        [[nodiscard]] bool Pop(UInt64& deadline, UInt32& id) noexcept
        {
            if (count_ == 0) { return false; }
            deadline = deadlines_[0];
            id = ids_[0];
            --count_;
            if (count_ > 0)
            {
                const UInt64 lastDeadline = deadlines_[count_];
                const UInt32 lastId = ids_[count_];
                SizeType index = 0;
                while (true)
                {
                    SizeType child = index * 2 + 1;
                    if (child >= count_) { break; }
                    const SizeType right = child + 1;
                    if (right < count_ && deadlines_[right] < deadlines_[child])
                    {
                        child = right;
                    }
                    if (lastDeadline <= deadlines_[child]) { break; }
                    deadlines_[index] = deadlines_[child];
                    ids_[index] = ids_[child];
                    index = child;
                }
                deadlines_[index] = lastDeadline;
                ids_[index] = lastId;
            }
            return true;
        }

        /// <summary>统计截止时刻不晚于 now 的任务数。</summary>
        /// <param name="now">当前时刻。</param>
        /// <returns>已到期数量。</returns>
        [[nodiscard]] SizeType CountExpired(UInt64 now) const noexcept
        {
            SizeType expired = 0;
            for (SizeType i = 0; i < count_; ++i)
            {
                if (deadlines_[i] <= now) { ++expired; }
            }
            return expired;
        }

    private:
        UInt64* deadlines_ = nullptr;
        UInt32* ids_ = nullptr;
        SizeType capacity_ = 0;
        SizeType count_ = 0;
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/HashIndex.h ----
// ============================================================================
//  ASL/Collections/HashIndex.h
//  UInt64 → UInt32 开放寻址哈希索引：splitmix64 + 线性探测 + 墓碑重哈希
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排索引、字符串驻留与对象 ID 映射经常需要把 64 位键映射到紧凑 32 位
//  编号，而通用字典的节点式分配缓存局部性较差。本文件使用连续槽数组、
//  2 的幂容量与位掩码取模，混合函数采用 splitmix64 最终器，查找/插入/删除
//  都在单条探测序列上完成；装载率超过 0.7 时自动扩容重哈希，墓碑在
//  重哈希时清除，避免探测链退化。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Collections
{
    /// <summary>64 位键到 32 位值的开放寻址哈希索引。</summary>
    class HashIndex final
    {
    public:
        /// <summary>哈希槽：键、值与使用状态。</summary>
        struct Slot
        {
            /// <summary>键值（State 为 0 时无意义）。</summary>
            UInt64 Key = 0;
            /// <summary>映射到的 32 位值。</summary>
            UInt32 Value = 0;
            /// <summary>槽状态：0 空，1 占用，2 墓碑。</summary>
            UInt8 State = 0;
        };

        /// <summary>构造空索引。</summary>
        HashIndex() = default;

        /// <summary>splitmix64 混合函数。</summary>
        /// <param name="key">原始 64 位键。</param>
        /// <returns>雪崩混合后的 64 位哈希值。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 key) noexcept
        {
            key += 0x9E3779B97F4A7C15ull;
            key = (key ^ (key >> 30)) * 0xBF58476D1CE4E5B9ull;
            key = (key ^ (key >> 27)) * 0x94D049BB133111EBull;
            return key ^ (key >> 31);
        }

        /// <summary>当前映射条目数。</summary>
        /// <returns>有效键值对个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return size_; }

        /// <summary>当前槽数组容量（2 的幂）。</summary>
        /// <returns>槽个数；未分配时为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return slots_.Count(); }

        /// <summary>清空所有映射但保留容量。</summary>
        void Clear()
        {
            for (SizeType i = 0; i < slots_.Count(); ++i)
            {
                slots_[i].State = 0;
                slots_[i].Key = 0;
                slots_[i].Value = 0;
            }
            size_ = 0;
            tombstones_ = 0;
        }

        /// <summary>预留容量以容纳期望条目数，必要时原地重哈希。</summary>
        /// <param name="expectedCount">期望下界。</param>
        /// <returns>成功（含已足够）返回 true。</returns>
        bool Reserve(SizeType expectedCount)
        {
            SizeType capacity = 8;
            while (capacity * 7 / 10 < expectedCount) { capacity *= 2; }
            if (capacity <= slots_.Count()) { return true; }
            return Rehash(capacity);
        }

        /// <summary>插入新键；键已存在时失败且不覆盖。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">关联值。</param>
        /// <returns>插入成功返回 true；键已存在返回 false。</returns>
        bool Insert(UInt64 key, UInt32 value)
        {
            if (!EnsureCapacity()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            SizeType firstTombstone = InvalidIndex;
            for (;;)
            {
                Slot& slot = slots_[index];
                if (slot.State == 0)
                {
                    if (firstTombstone != InvalidIndex)
                    {
                        --tombstones_;
                        Slot& target = slots_[firstTombstone];
                        target.Key = key;
                        target.Value = value;
                        target.State = 1;
                    }
                    else
                    {
                        slot.Key = key;
                        slot.Value = value;
                        slot.State = 1;
                    }
                    ++size_;
                    return true;
                }
                if (slot.State == 2)
                {
                    if (firstTombstone == InvalidIndex) { firstTombstone = index; }
                }
                else if (slot.Key == key)
                {
                    return false;
                }
                index = (index + 1) & mask;
            }
        }

        /// <summary>写入键值：键存在时覆盖值，不存在时插入。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">新值。</param>
        /// <returns>创建了新条目返回 true，覆盖已有条目返回 false。</returns>
        bool Set(UInt64 key, UInt32 value)
        {
            if (!EnsureCapacity()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            SizeType firstTombstone = InvalidIndex;
            for (;;)
            {
                Slot& slot = slots_[index];
                if (slot.State == 0)
                {
                    if (firstTombstone != InvalidIndex)
                    {
                        --tombstones_;
                        Slot& target = slots_[firstTombstone];
                        target.Key = key;
                        target.Value = value;
                        target.State = 1;
                    }
                    else
                    {
                        slot.Key = key;
                        slot.Value = value;
                        slot.State = 1;
                    }
                    ++size_;
                    return true;
                }
                if (slot.State == 2)
                {
                    if (firstTombstone == InvalidIndex) { firstTombstone = index; }
                }
                else if (slot.Key == key)
                {
                    slot.Value = value;
                    return false;
                }
                index = (index + 1) & mask;
            }
        }

        /// <summary>按键查找关联值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">命中时写入关联值，未命中保持不变。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Find(UInt64 key, UInt32& value) const noexcept
        {
            if (slots_.IsEmpty()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            const SizeType slots_Count = slots_.Count();
            for (SizeType probe = 0; probe < slots_Count; ++probe)
            {
                const Slot& slot = slots_[index];
                if (slot.State == 0) { return false; }
                if (slot.State == 1 && slot.Key == key)
                {
                    value = slot.Value;
                    return true;
                }
                index = (index + 1) & mask;
            }
            return false;
        }

        /// <summary>按键删除条目（写入墓碑）。</summary>
        /// <param name="key">键。</param>
        /// <returns>键存在并删除返回 true；不存在返回 false。</returns>
        bool Erase(UInt64 key) noexcept
        {
            if (slots_.IsEmpty()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            for (SizeType probe = 0; probe < slots_.Count(); ++probe)
            {
                Slot& slot = slots_[index];
                if (slot.State == 0) { return false; }
                if (slot.State == 1 && slot.Key == key)
                {
                    slot.State = 2;
                    --size_;
                    ++tombstones_;
                    return true;
                }
                index = (index + 1) & mask;
            }
            return false;
        }

        /// <summary>只读访问槽数组（用于遍历或诊断）。</summary>
        /// <returns>槽列表常量引用。</returns>
        [[nodiscard]] const List<Slot>& Slots() const noexcept { return slots_; }

    private:
        bool EnsureCapacity()
        {
            const SizeType capacity = slots_.Count();
            if (capacity == 0) { return Rehash(8); }
            if ((size_ + tombstones_ + 1) * 10 >= capacity * 7)
            {
                SizeType next = capacity;
                if (size_ * 10 >= capacity * 5 || tombstones_ > size_)
                {
                    next = capacity < 8 ? 8 : capacity * 2;
                    if (size_ * 10 < capacity * 5 && next == capacity)
                    {
                        next = capacity * 2;
                    }
                }
                else
                {
                    next = capacity * 2;
                }
                return Rehash(next);
            }
            return true;
        }

        bool Rehash(SizeType newCapacity)
        {
            List<Slot> fresh;
            fresh.Resize(newCapacity);
            for (SizeType i = 0; i < slots_.Count(); ++i)
            {
                const Slot& old = slots_[i];
                if (old.State != 1) { continue; }
                const SizeType mask = newCapacity - 1;
                SizeType index = static_cast<SizeType>(Mix(old.Key)) & mask;
                while (fresh[index].State == 1)
                {
                    index = (index + 1) & mask;
                }
                fresh[index] = old;
            }
            slots_ = std::move(fresh);
            tombstones_ = 0;
            return true;
        }

        List<Slot> slots_;
        SizeType size_ = 0;
        SizeType tombstones_ = 0;
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/SortOps.h ----
// ============================================================================
//  ASL/Collections/SortOps.h
//  内省排序快速路径：小数组插入排序 + 三点取中快排 + 堆排序兜底
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用 List<T>::Sort 面向所有比较器与迭代器，难以针对连续原始数组做
//  专门的分支与尾递归消除。本文件提供零分配、原地内省排序：
//  * 长度 ≤ 24 的分区使用插入排序（对常见小列表近乎线性）；
//  * 大分区用三点取中选主元、Hoare 双向扫描、尾递归消除；
//  * 递归深度超过 2*floor(log2 n) 时切换堆排序，最坏 O(n log n)。
//  比较器必须满足严格弱序；不保证相等元素的原始顺序。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>连续数组的原地内省排序。</summary>
    class SortOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortOps() = delete;

        /// <summary>以严格弱序比较器排序原始数组区间。</summary>
        /// <typeparam name="T">元素类型，须可移动赋值。</typeparam>
        /// <typeparam name="TComparison">返回 a &lt; b 的比较器类型。</typeparam>
        /// <param name="data">数组首指针（可为空，此时 count 必须为 0）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void Sort(T* data, SizeType count, TComparison comparison)
        {
            if (data == nullptr || count < 2) { return; }
            SizeType depth = 0;
            SizeType size = count;
            while (size > InsertionThreshold)
            {
                if (depth >= 2 * FloorLog2(size))
                {
                    HeapSort(data, size, comparison);
                    return;
                }
                ++depth;
                const SizeType pivot = Partition(data, size, comparison);
                const SizeType leftSize = pivot;
                const SizeType rightSize = size - pivot - 1;
                if (leftSize < rightSize)
                {
                    Sort(data, leftSize, comparison);
                    data += pivot + 1;
                    size = rightSize;
                }
                else
                {
                    Sort(data + pivot + 1, rightSize, comparison);
                    size = leftSize;
                }
            }
            InsertionSort(data, size, comparison);
        }

        /// <summary>以默认升序排序原始数组区间。</summary>
        /// <typeparam name="T">元素类型，须支持 operator&lt; 与移动赋值。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void Sort(T* data, SizeType count)
        {
            Sort(data, count, [](const T& a, const T& b) { return a < b; });
        }

        /// <summary>以严格弱序比较器原地排序 List。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">比较器类型。</typeparam>
        /// <param name="list">待排序列表。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        template <typename T, typename TComparison>
        static void SortList(List<T>& list, TComparison comparison)
        {
            if (list.IsEmpty()) { return; }
            Sort(&list[0], list.Count(), comparison);
        }

        /// <summary>按默认升序原地排序 List。</summary>
        /// <typeparam name="T">元素类型，须支持 operator&lt;。</typeparam>
        /// <param name="list">待排序列表。</param>
        template <typename T>
        static void SortList(List<T>& list)
        {
            SortList(list, [](const T& a, const T& b) { return a < b; });
        }

        /// <summary>检查区间是否已按比较器非递减排列。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <typeparam name="TComparison">比较器类型。</typeparam>
        /// <param name="data">数组首指针。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="comparison">严格弱序比较器。</param>
        /// <returns>已排序返回 true；空区间返回 true。</returns>
        template <typename T, typename TComparison>
        [[nodiscard]] static bool IsSorted(const T* data, SizeType count,
                                           TComparison comparison)
        {
            for (SizeType i = 1; i < count; ++i)
            {
                if (comparison(data[i], data[i - 1])) { return false; }
            }
            return true;
        }

    private:
        static constexpr SizeType InsertionThreshold = 24;

        static SizeType FloorLog2(SizeType value) noexcept
        {
            SizeType result = 0;
            while (value > 1) { value >>= 1; ++result; }
            return result;
        }

        template <typename T, typename TComparison>
        static void InsertionSort(T* data, SizeType count, TComparison comparison)
        {
            for (SizeType i = 1; i < count; ++i)
            {
                T item = std::move(data[i]);
                SizeType j = i;
                while (j > 0 && comparison(item, data[j - 1]))
                {
                    data[j] = std::move(data[j - 1]);
                    --j;
                }
                data[j] = std::move(item);
            }
        }

        template <typename T, typename TComparison>
        static SizeType Partition(T* data, SizeType count, TComparison comparison)
        {
            const SizeType mid = count / 2;
            if (comparison(data[mid], data[0])) { Swap(data[0], data[mid]); }
            if (comparison(data[count - 1], data[0])) { Swap(data[0], data[count - 1]); }
            if (comparison(data[count - 1], data[mid])) { Swap(data[mid], data[count - 1]); }
            const T pivot = data[mid];
            Swap(data[mid], data[count - 1]);
            SizeType store = 0;
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (comparison(data[i], pivot))
                {
                    if (store != i) { Swap(data[store], data[i]); }
                    ++store;
                }
            }
            Swap(data[store], data[count - 1]);
            return store;
        }

        template <typename T>
        static void Swap(T& left, T& right)
        {
            T temp = std::move(left);
            left = std::move(right);
            right = std::move(temp);
        }

        template <typename T, typename TComparison>
        static void SiftDown(T* data, SizeType start, SizeType count,
                             TComparison comparison)
        {
            SizeType root = start;
            while (root * 2 + 1 < count)
            {
                SizeType child = root * 2 + 1;
                if (child + 1 < count && comparison(data[child], data[child + 1]))
                {
                    ++child;
                }
                if (!comparison(data[root], data[child])) { return; }
                Swap(data[root], data[child]);
                root = child;
            }
        }

        template <typename T, typename TComparison>
        static void HeapSort(T* data, SizeType count, TComparison comparison)
        {
            for (SizeType start = count / 2; start > 0; --start)
            {
                SiftDown(data, start - 1, count, comparison);
            }
            for (SizeType end = count; end > 1; --end)
            {
                Swap(data[0], data[end - 1]);
                SiftDown(data, 0, end - 1, comparison);
            }
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/IntervalMerge.h ----
// ============================================================================
//  ASL/Collections/IntervalMerge.h
//  半开区间归并快速路径：已排序单遍合并 + 排序合并 + 覆盖长度
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  区间调度、内存段与时间窗合并常得到 [begin, end) 区间列表。逐对检查
//  或反复插入会退化为平方；本文件单遍线性扫描已按起点排序的区间，把
//  重叠或首尾相接的区间合并（可配置是否合并相接），并跳过空区间
//  （begin >= end）。SortAndMerge 先按起点排序再合并，输出容量不足返回
//  false 且不修改输出计数。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Collections
{
    /// <summary>半开区间归并工具。</summary>
    class IntervalMerge final
    {
    public:
        /// <summary>半开区间 [Begin, End)，Begin &gt;= End 视为空区间并忽略。</summary>
        struct Interval
        {
            /// <summary>区间起点（含）。</summary>
            Int64 Begin = 0;
            /// <summary>区间终点（不含）。</summary>
            Int64 End = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        IntervalMerge() = delete;

        /// <summary>合并已按 Begin 升序排列的区间列表。</summary>
        /// <param name="input">已排序区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出缓冲容量（至少为有效区间数）。</param>
        /// <param name="outputCount">成功时写入合并后的区间数；失败保持不变。</param>
        /// <param name="mergeTouching">true 时 next.Begin == current.End 也合并。</param>
        /// <returns>容量足够并成功返回 true；容量不足或参数非法返回 false。</returns>
        [[nodiscard]] static bool TryMergeSorted(const Interval* input, SizeType count,
                                                  Interval* output, SizeType capacity,
                                                  SizeType& outputCount,
                                                  bool mergeTouching = true)
        {
            if (input == nullptr && count != 0) { return false; }
            SizeType produced = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Interval& current = input[i];
                if (current.Begin >= current.End) { continue; }
                if (produced > 0)
                {
                    Interval& last = output[produced - 1];
                    const bool extend = mergeTouching
                                            ? (current.Begin <= last.End)
                                            : (current.Begin < last.End);
                    if (extend)
                    {
                        if (current.End > last.End) { last.End = current.End; }
                        continue;
                    }
                }
                if (produced >= capacity) { return false; }
                output[produced++] = current;
            }
            outputCount = produced;
            return true;
        }

        /// <summary>把任意顺序的区间排序后合并到输出缓冲。</summary>
        /// <param name="intervals">输入区间数组（不会被修改）。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出缓冲容量（至少为有效区间数）。</param>
        /// <param name="outputCount">成功时写入合并后的区间数；失败保持不变。</param>
        /// <param name="mergeTouching">true 时首尾相接也合并。</param>
        /// <returns>成功返回 true；容量不足或参数非法返回 false。</returns>
        [[nodiscard]] static bool SortAndMerge(const Interval* intervals,
                                                SizeType count, Interval* output,
                                                SizeType capacity,
                                                SizeType& outputCount,
                                                bool mergeTouching = true)
        {
            if (intervals == nullptr && count != 0) { return false; }
            if (count == 0)
            {
                outputCount = 0;
                return true;
            }
            List<Interval> copy;
            copy.Resize(count);
            for (SizeType i = 0; i < count; ++i) { copy[i] = intervals[i]; }
            SortOps::Sort(&copy[0], count, [](const Interval& a, const Interval& b) {
                if (a.Begin != b.Begin) { return a.Begin < b.Begin; }
                return a.End < b.End;
            });
            return TryMergeSorted(&copy[0], count, output, capacity, outputCount,
                                  mergeTouching);
        }

        /// <summary>计算合并后的总覆盖长度（半开区间并集大小）。</summary>
        /// <param name="intervals">已排序区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="mergeTouching">首尾相接是否合并（不影响总长度）。</param>
        /// <returns>所有非空区间并集的总长度（UInt64 累加）。</returns>
        [[nodiscard]] static UInt64 CoveredLength(const Interval* intervals,
                                                    SizeType count,
                                                    bool mergeTouching = true)
        {
            if (intervals == nullptr || count == 0) { return 0; }
            List<Interval> merged;
            merged.Resize(count);
            SizeType produced = 0;
            if (!TryMergeSorted(intervals, count, &merged[0], count, produced,
                                mergeTouching))
            {
                return 0;
            }
            UInt64 total = 0;
            for (SizeType i = 0; i < produced; ++i)
            {
                total += static_cast<UInt64>(merged[i].End - merged[i].Begin);
            }
            return total;
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/LruIndex.h ----
// ============================================================================
//  ASL/Collections/LruIndex.h
//  整数键 LRU 索引：外部数组双向链表，O(1) 命中提升与容量淘汰
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  缓存索引、页表与句柄池常用固定容量 LRU 策略。标准实现需要哈希表加
//  链表节点分配；本文件面向 UInt32 键，在调用方提供的键与前驱/后继数组
//  中维护 MRU→LRU 链表，命中即移到表头，满容量时直接复用表尾槽位，
//  全部零动态分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>绑定外部数组的定长 UInt32 键 LRU 索引。</summary>
    class LruIndex final
    {
    public:
        /// <summary>无效键/无淘汰哨兵值。</summary>
        /// <returns>0xFFFFFFFF。</returns>
        [[nodiscard]] static constexpr UInt32 NoKey() noexcept
        {
            return 0xFFFFFFFFu;
        }

        /// <summary>构造未绑定的空索引。</summary>
        LruIndex() noexcept = default;

        /// <summary>绑定键与链表数组并清空。</summary>
        /// <param name="keys">UInt32 键数组。</param>
        /// <param name="prev">前驱下标数组。</param>
        /// <param name="next">后继下标数组。</param>
        /// <param name="capacity">最大缓存槽数。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* keys, Int32* prev, Int32* next,
                                  SizeType capacity) noexcept
        {
            if (keys == nullptr || prev == nullptr || next == nullptr ||
                capacity == 0)
            {
                return false;
            }
            keys_ = keys;
            prev_ = prev;
            next_ = next;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空索引并标记所有槽位空闲。</summary>
        void Clear() noexcept
        {
            if (keys_ == nullptr) { return; }
            for (SizeType i = 0; i < capacity_; ++i)
            {
                keys_[i] = NoKey();
                prev_[i] = -2;
                next_[i] = -2;
            }
            head_ = -1;
            tail_ = -1;
            count_ = 0;
        }

        /// <summary>当前缓存条目数。</summary>
        /// <returns>活动条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>缓存容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>查询键是否存在且不改变顺序。</summary>
        /// <param name="key">目标键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt32 key) const noexcept
        {
            return FindNode(key) >= 0;
        }

        /// <summary>命中键时将其提升到 MRU。</summary>
        /// <param name="key">目标键。</param>
        /// <returns>存在并提升返回 true；未命中返回 false。</returns>
        [[nodiscard]] bool Touch(UInt32 key) noexcept
        {
            const Int32 node = FindNode(key);
            if (node < 0) { return false; }
            MoveToFront(node);
            return true;
        }

        /// <summary>插入或提升键，必要时淘汰 LRU 条目。</summary>
        /// <param name="key">目标键。</param>
        /// <param name="evicted">成功时写入被淘汰键；无淘汰为 NoKey()。</param>
        /// <returns>写入或提升的槽位下标；未绑定返回 -1。</returns>
        [[nodiscard]] Int32 InsertOrTouch(UInt32 key, UInt32& evicted) noexcept
        {
            evicted = NoKey();
            if (keys_ == nullptr) { return -1; }
            const Int32 existing = FindNode(key);
            if (existing >= 0)
            {
                MoveToFront(existing);
                return existing;
            }
            Int32 slot = -1;
            for (SizeType i = 0; i < capacity_; ++i)
            {
                if (prev_[i] == -2) { slot = static_cast<Int32>(i); break; }
            }
            if (slot < 0)
            {
                slot = tail_;
                if (slot < 0) { return -1; }
                evicted = keys_[slot];
                Detach(slot);
                --count_;
            }
            keys_[slot] = key;
            LinkFront(slot);
            ++count_;
            return slot;
        }

        /// <summary>读取最久未使用键。</summary>
        /// <param name="key">成功时写入键。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool LeastRecentKey(UInt32& key) const noexcept
        {
            if (tail_ < 0) { return false; }
            key = keys_[tail_];
            return true;
        }

        /// <summary>读取最近使用键。</summary>
        /// <param name="key">成功时写入键。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool MostRecentKey(UInt32& key) const noexcept
        {
            if (head_ < 0) { return false; }
            key = keys_[head_];
            return true;
        }

        /// <summary>按键删除条目。</summary>
        /// <param name="key">目标键。</param>
        /// <returns>找到并删除返回 true。</returns>
        [[nodiscard]] bool Remove(UInt32 key) noexcept
        {
            const Int32 node = FindNode(key);
            if (node < 0) { return false; }
            Detach(node);
            keys_[node] = NoKey();
            prev_[node] = -2;
            next_[node] = -2;
            --count_;
            return true;
        }

    private:
        [[nodiscard]] Int32 FindNode(UInt32 key) const noexcept
        {
            for (Int32 node = head_; node >= 0; node = next_[node])
            {
                if (keys_[node] == key) { return node; }
            }
            return -1;
        }

        void Detach(Int32 node) noexcept
        {
            const Int32 older = next_[node];
            const Int32 newer = prev_[node];
            if (newer >= 0) { next_[newer] = older; }
            else { head_ = older; }
            if (older >= 0) { prev_[older] = newer; }
            else { tail_ = newer; }
            prev_[node] = -1;
            next_[node] = -1;
        }

        void LinkFront(Int32 node) noexcept
        {
            prev_[node] = -1;
            next_[node] = head_;
            if (head_ >= 0) { prev_[head_] = node; }
            head_ = node;
            if (tail_ < 0) { tail_ = node; }
        }

        void MoveToFront(Int32 node) noexcept
        {
            if (node == head_) { return; }
            Detach(node);
            LinkFront(node);
        }

        UInt32* keys_ = nullptr;
        Int32* prev_ = nullptr;
        Int32* next_ = nullptr;
        SizeType capacity_ = 0;
        Int32 head_ = -1;
        Int32 tail_ = -1;
        SizeType count_ = 0;
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/MedianTracker.h ----
// ============================================================================
//  ASL/Collections/MedianTracker.h
//  固定容量有序样本统计：二分插入 + O(1) 中位数/极值/百分位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  延迟采样、分数分布与滑动窗口统计常维护少量样本并频繁读取中位数或
//  百分位。每次排序全部样本开销大；本文件在调用方提供的 Int32 缓冲中
//  保持升序，插入时二分定位后一次搬移，中位数、极值、百分位与包含查询
//  随即可得，全程零分配且容量不足时显式失败。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>固定容量升序样本集合与统计查询。</summary>
    class MedianTracker final
    {
    public:
        /// <summary>构造未绑定存储的空跟踪器。</summary>
        MedianTracker() noexcept = default;

        /// <summary>绑定调用方存储并清空样本计数。</summary>
        /// <param name="storage">可写 Int32 数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>绑定成功返回 true；空指针或零容量返回 false。</returns>
        [[nodiscard]] bool Bind(Int32* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0) { return false; }
            data_ = storage;
            capacity_ = capacity;
            size_ = 0;
            return true;
        }

        /// <summary>清空样本计数（不修改底层数组内容）。</summary>
        void Clear() noexcept { size_ = 0; }

        /// <summary>当前样本个数。</summary>
        /// <returns>已插入样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return size_; }

        /// <summary>样本容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>是否已满。</summary>
        /// <returns>样本数等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return size_ >= capacity_; }

        /// <summary>保持升序插入一个样本。</summary>
        /// <param name="value">待插入值。</param>
        /// <returns>未绑定或已满返回 false；插入成功返回 true。</returns>
        [[nodiscard]] bool Add(Int32 value) noexcept
        {
            if (data_ == nullptr || size_ >= capacity_) { return false; }
            SizeType low = 0;
            SizeType high = size_;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data_[mid] <= value) { low = mid + 1; }
                else { high = mid; }
            }
            for (SizeType i = size_; i > low; --i) { data_[i] = data_[i - 1]; }
            data_[low] = value;
            ++size_;
            return true;
        }

        /// <summary>读取升序样本中指定下标的元素。</summary>
        /// <param name="index">0 基下标。</param>
        /// <param name="result">成功时写入元素值。</param>
        /// <returns>下标有效返回 true；否则返回 false。</returns>
        [[nodiscard]] bool ValueAt(SizeType index, Int32& result) const noexcept
        {
            if (index >= size_) { return false; }
            result = data_[index];
            return true;
        }

        /// <summary>计算中位数（偶数个样本时取中间两值平均）。</summary>
        /// <param name="result">非空时写入中位数。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Median(double& result) const noexcept
        {
            if (size_ == 0) { return false; }
            const SizeType mid = size_ / 2;
            if ((size_ & 1u) != 0) { result = static_cast<double>(data_[mid]); }
            else
            {
                result = (static_cast<double>(data_[mid - 1]) +
                          static_cast<double>(data_[mid])) * 0.5;
            }
            return true;
        }

        /// <summary>按最近排名取百分位（下标 floor(percent × (n-1) / 100)）。</summary>
        /// <param name="percent">百分位，范围 0..100，越界时钳制。</param>
        /// <param name="result">非空时写入对应样本。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Percentile(UInt32 percent, Int32& result) const noexcept
        {
            if (size_ == 0) { return false; }
            if (percent > 100u) { percent = 100u; }
            const SizeType index = (size_ - 1) * static_cast<SizeType>(percent) / 100;
            result = data_[index];
            return true;
        }

        /// <summary>读取最小值。</summary>
        /// <param name="result">非空时写入最小值。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Min(Int32& result) const noexcept
        {
            if (size_ == 0) { return false; }
            result = data_[0];
            return true;
        }

        /// <summary>读取最大值。</summary>
        /// <param name="result">非空时写入最大值。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Max(Int32& result) const noexcept
        {
            if (size_ == 0) { return false; }
            result = data_[size_ - 1];
            return true;
        }

        /// <summary>判断样本集合是否包含指定值（二分查找）。</summary>
        /// <param name="value">查找值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int32 value) const noexcept
        {
            SizeType low = 0;
            SizeType high = size_;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data_[mid] < value) { low = mid + 1; }
                else { high = mid; }
            }
            return low < size_ && data_[low] == value;
        }

    private:
        Int32* data_ = nullptr;
        SizeType size_ = 0;
        SizeType capacity_ = 0;
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/OrderStatistic.h ----
// ============================================================================
//  ASL/Collections/OrderStatistic.h
//  外部树数组上的 Fenwick 顺序统计：O(log n) 前缀和与按频次查找
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  滑动窗口频次、权重抽样与排名查询需要动态累加非负权并求"第 k 个单元"
//  落在哪个下标。每次线性扫描前缀和在窗口较大时退化；本文件把调用方提供
//  的 size+1 项数组当作 Fenwick 树，按最低位跳跃更新与求和，并用二进制
//  提升一次定位顺序统计位置，零额外分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>绑定外部数组的 Fenwick 树与顺序统计查询。</summary>
    class OrderStatistic final
    {
    public:
        /// <summary>构造未绑定数组的空树。</summary>
        OrderStatistic() noexcept = default;

        /// <summary>绑定调用方提供的 Fenwick 树数组并清零。</summary>
        /// <param name="tree">长度至少为 size+1 的可写数组。</param>
        /// <param name="size">逻辑元素个数。</param>
        /// <returns>绑定成功返回 true；空指针或 size 为 0 返回 false。</returns>
        [[nodiscard]] bool Bind(UInt32* tree, SizeType size) noexcept
        {
            if (tree == nullptr || size == 0) { return false; }
            tree_ = tree;
            size_ = size;
            Reset();
            return true;
        }

        /// <summary>把整棵树清零并重置为无权重状态。</summary>
        void Reset() noexcept
        {
            if (tree_ == nullptr) { return; }
            for (SizeType i = 0; i <= size_; ++i) { tree_[i] = 0; }
        }

        /// <summary>返回逻辑元素个数。</summary>
        /// <returns>元素个数；未绑定为 0。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>给指定下标的权重累加非负增量。</summary>
        /// <param name="index">0 基下标。</param>
        /// <param name="delta">增量。</param>
        /// <returns>下标合法返回 true；未绑定或越界返回 false。</returns>
        [[nodiscard]] bool Add(SizeType index, UInt32 delta) noexcept
        {
            if (tree_ == nullptr || index >= size_) { return false; }
            for (SizeType i = index + 1; i <= size_; i += i & (~i + 1))
            {
                tree_[i] += delta;
            }
            return true;
        }

        /// <summary>查询前 count 个元素的权重和。</summary>
        /// <param name="count">元素个数，大于 size 时按 size 处理。</param>
        /// <returns>[0, min(count, Size())) 的权重和。</returns>
        [[nodiscard]] UInt32 PrefixSum(SizeType count) const noexcept
        {
            if (tree_ == nullptr || count == 0) { return 0; }
            if (count > size_) { count = size_; }
            UInt32 sum = 0;
            for (SizeType i = count; i > 0; i -= i & (~i + 1)) { sum += tree_[i]; }
            return sum;
        }

        /// <summary>查询半开区间 [begin, end) 的权重和。</summary>
        /// <param name="begin">起始下标，超过 size 时钳制。</param>
        /// <param name="end">结束下标，超过 size 时钳制。</param>
        /// <returns>区间权重和；end 不大于 begin 时返回 0。</returns>
        [[nodiscard]] UInt32 RangeSum(SizeType begin, SizeType end) const noexcept
        {
            if (end <= begin) { return 0; }
            return PrefixSum(end) - PrefixSum(begin);
        }

        /// <summary>返回全部元素的权重和。</summary>
        /// <returns>总权重。</returns>
        [[nodiscard]] UInt32 Total() const noexcept { return PrefixSum(size_); }

        /// <summary>按权重序号查找所在下标。</summary>
        /// <param name="order">0 基权重序号，范围为 [0, Total())。</param>
        /// <returns>最小满足前缀和大于 order 的下标；越界或无权重返回 Size()。</returns>
        [[nodiscard]] SizeType FindByOrder(UInt32 order) const noexcept
        {
            if (tree_ == nullptr || order >= Total()) { return size_; }
            SizeType index = 0;
            UInt32 accumulated = 0;
            SizeType step = 1;
            while ((step << 1) <= size_) { step <<= 1; }
            for (; step != 0; step >>= 1)
            {
                const SizeType next = index + step;
                if (next <= size_ && accumulated + tree_[next] <= order)
                {
                    index = next;
                    accumulated += tree_[next];
                }
            }
            return index < size_ ? index : size_;
        }

    private:
        UInt32* tree_ = nullptr;
        SizeType size_ = 0;
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/RingBuffer.h ----
// ============================================================================
//  ASL/Collections/RingBuffer.h
//  2 的幂容量字节环形缓冲：掩码取模、零分配、批量入队/出队视图
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  串口/管道读取与网络流拼接常用定长环形缓冲暂存未消费字节。用取模运算
//  维护读写指针会在每次索引时产生除法指令；本文件要求容量为 2 的幂，
//  以位与掩码替代取模，支持批量写入（返回实际写入量）、批量消费与
//  连续可读视图（跨尾回绕时给出第一段，调用方循环读取）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Collections
{
    /// <summary>基于调用方提供的 2 的幂容量字节缓冲的环形队列。</summary>
    class RingBuffer final
    {
    public:
        /// <summary>构造空环形缓冲（未绑定存储）。</summary>
        RingBuffer() noexcept = default;

        /// <summary>绑定外部存储并复位读写指针。</summary>
        /// <param name="storage">外部字节数组，长度必须为 2 的幂且非 0。</param>
        /// <param name="capacity">字节容量。</param>
        /// <returns>容量合法并绑定成功返回 true；否则保持原有状态返回 false。</returns>
        [[nodiscard]] bool Bind(UInt8* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0 || (capacity & (capacity - 1)) != 0)
            {
                return false;
            }
            storage_ = storage;
            mask_ = capacity - 1;
            head_ = 0;
            count_ = 0;
            return true;
        }

        /// <summary>清空队列但保留外部存储绑定。</summary>
        void Clear() noexcept
        {
            head_ = 0;
            count_ = 0;
        }

        /// <summary>当前已存字节数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>绑定容量。</summary>
        /// <returns>容量字节数；未绑定时为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return storage_ == nullptr ? 0 : mask_ + 1;
        }

        /// <summary>队列是否为空。</summary>
        /// <returns>无字节返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count_ == 0; }

        /// <summary>队列是否已满。</summary>
        /// <returns>已存字节等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return storage_ != nullptr && count_ == mask_ + 1;
        }

        /// <summary>从队尾写入单个字节。</summary>
        /// <param name="value">待写入字节。</param>
        /// <returns>成功返回 true；未绑定或已满返回 false。</returns>
        [[nodiscard]] bool PushBack(UInt8 value) noexcept
        {
            if (storage_ == nullptr || count_ == mask_ + 1) { return false; }
            storage_[(head_ + count_) & mask_] = value;
            ++count_;
            return true;
        }

        /// <summary>从队尾批量写入字节，写满即止。</summary>
        /// <param name="bytes">待写入字节视图。</param>
        /// <returns>实际写入的字节数（0 到 min(bytes.Length(), 剩余容量)）。</returns>
        SizeType PushBack(StringView bytes) noexcept
        {
            if (storage_ == nullptr) { return 0; }
            SizeType written = 0;
            while (written < bytes.Length() && count_ < mask_ + 1)
            {
                storage_[(head_ + count_) & mask_] =
                    static_cast<UInt8>(bytes[written]);
                ++count_;
                ++written;
            }
            return written;
        }

        /// <summary>弹出队首单个字节。</summary>
        /// <param name="value">成功时写入字节；失败保持不变。</param>
        /// <returns>成功返回 true；空队列或未绑定返回 false。</returns>
        [[nodiscard]] bool PopFront(UInt8& value) noexcept
        {
            if (storage_ == nullptr || count_ == 0) { return false; }
            value = storage_[head_];
            head_ = (head_ + 1) & mask_;
            --count_;
            return true;
        }

        /// <summary>获取队首连续可读片段（不跨回绕点）。</summary>
        /// <returns>连续可读字节视图；空队列或未绑定返回空视图。</returns>
        [[nodiscard]] StringView FrontContiguous() const noexcept
        {
            if (storage_ == nullptr || count_ == 0) { return StringView(); }
            const SizeType untilEnd = (mask_ + 1) - head_;
            const SizeType size = count_ < untilEnd ? count_ : untilEnd;
            return StringView(reinterpret_cast<const char*>(storage_ + head_), size);
        }

        /// <summary>从队首消费指定字节数。</summary>
        /// <param name="count">消费字节数；超过当前长度时全部消费。</param>
        /// <returns>实际消费的字节数。</returns>
        SizeType Consume(SizeType count) noexcept
        {
            if (count > count_) { count = count_; }
            head_ = (head_ + count) & mask_;
            count_ -= count;
            return count;
        }

    private:
        UInt8* storage_ = nullptr;
        SizeType mask_ = 0;
        SizeType head_ = 0;
        SizeType count_ = 0;
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/SortedArrayOps.h ----
// ============================================================================
//  ASL/Collections/SortedArrayOps.h
//  有序数组二分定位与移动插入/删除：无分配原地维护
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  小规模有序集合、排名表与优先级数组在元素较少时比树结构更紧凑，
//  但 std::vector 式插入会反复搬移与扩容。本文件在调用方提供的固定容量
//  数组上实现 O(log n) 定位、单次后移插入、前移删除与相邻去重，配合
//  连续存储获得更好的缓存局部性。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>升序数组的二分查找与原地维护工具。</summary>
    class SortedArrayOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedArrayOps() = delete;

        /// <summary>返回第一个不小于 value 的下标。</summary>
        /// <typeparam name="T">可比较元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">查找值。</param>
        /// <returns>插入位置；全部小于 value 时返回 count。</returns>
        template <typename T>
        [[nodiscard]] static SizeType LowerBound(const T* data, SizeType count,
                                                  const T& value) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] < value) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>返回第一个大于 value 的下标。</summary>
        /// <typeparam name="T">可比较元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">查找值。</param>
        /// <returns>上界位置；全部不大于 value 时返回 count。</returns>
        template <typename T>
        [[nodiscard]] static SizeType UpperBound(const T* data, SizeType count,
                                                  const T& value) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (!(value < data[mid])) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>判断升序数组是否包含 value。</summary>
        /// <typeparam name="T">可比较元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">查找值。</param>
        /// <returns>存在相等元素返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Contains(const T* data, SizeType count,
                                             const T& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType pos = LowerBound(data, count, value);
            return pos < count && !(value < data[pos]) && !(data[pos] < value);
        }

        /// <summary>把 value 插入升序数组并保持有序（允许重复值）。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="data">固定容量数组。</param>
        /// <param name="count">当前元素个数，成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>空间足够并插入成功返回 true；满或空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool Insert(T* data, SizeType& count,
                                           SizeType capacity, const T& value)
        {
            if (data == nullptr || count >= capacity) { return false; }
            const SizeType pos = UpperBound(data, count, value);
            for (SizeType i = count; i > pos; --i) { data[i] = data[i - 1]; }
            data[pos] = value;
            ++count;
            return true;
        }

        /// <summary>删除升序数组中第一个等于 value 的元素。</summary>
        /// <typeparam name="T">可比较且可赋值元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">当前元素个数，成功时减 1。</param>
        /// <param name="value">待删除值。</param>
        /// <returns>找到并删除返回 true；未找到或空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool Erase(T* data, SizeType& count, const T& value)
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType pos = LowerBound(data, count, value);
            if (pos >= count || value < data[pos] || data[pos] < value)
            {
                return false;
            }
            for (SizeType i = pos; i + 1 < count; ++i) { data[i] = data[i + 1]; }
            --count;
            return true;
        }

        /// <summary>原地去除升序数组中的相邻重复元素。</summary>
        /// <typeparam name="T">可比较且可赋值元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数；空指针返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Unique(T* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType write = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[write - 1] < data[i] || data[i] < data[write - 1])
                {
                    data[write++] = data[i];
                }
            }
            return write;
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/StaticBitVector.h ----
// ============================================================================
//  ASL/Collections/StaticBitVector.h
//  定点位向量快速路径：首字/尾字掩码 + 分字 popcount 的 Rank/Select
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  压缩索引、布隆过滤与倒排位图需要对 UInt64 位向量做置位、计数、前缀
//  排名与选择第 k 个置位。按位循环在稀疏或长向量上很慢；本文件按字使用
//  六十四位字内计数，Rank 只累加完整字并屏蔽边界，Select 先按字计数跳跃
//  再在目标字内逐位定位，边界检查统一钳制。
// ============================================================================

#include "../Core/Types.h"
#include "BitsetPerfKernels.h"

namespace ASL::Collections
{
    /// <summary>基于外部 UInt64 字数组的位向量统计与定位工具。</summary>
    class StaticBitVector final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StaticBitVector() = delete;

        /// <summary>清零整个字数组。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="wordCount">字个数。</param>
        static void ClearAll(UInt64* words, SizeType wordCount) noexcept
        {
            if (words == nullptr) { return; }
            for (SizeType i = 0; i < wordCount; ++i) { words[i] = 0; }
        }

        /// <summary>置位指定下标（越界忽略）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>下标在范围内并成功置位返回 true。</returns>
        [[nodiscard]] static bool SetBit(UInt64* words, SizeType bitCount,
                                           SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitIndex >= bitCount) { return false; }
            words[bitIndex / 64] |= (1ull << (bitIndex % 64));
            return true;
        }

        /// <summary>清除指定下标（越界忽略）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>下标在范围内返回 true。</returns>
        [[nodiscard]] static bool ClearBit(UInt64* words, SizeType bitCount,
                                             SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitIndex >= bitCount) { return false; }
            words[bitIndex / 64] &= ~(1ull << (bitIndex % 64));
            return true;
        }

        /// <summary>读取指定下标的位值。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>位为 1 返回 true；为 0 或越界返回 false。</returns>
        [[nodiscard]] static bool GetBit(const UInt64* words, SizeType bitCount,
                                           SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitIndex >= bitCount) { return false; }
            return ((words[bitIndex / 64] >> (bitIndex % 64)) & 1ull) != 0;
        }

        /// <summary>统计逻辑位范围内置位的总数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType Count(const UInt64* words, SizeType bitCount) noexcept
        {
            if (words == nullptr || bitCount == 0) { return 0; }
            const SizeType fullWords = bitCount / 64;
            const SizeType remainder = bitCount % 64;
            SizeType total = 0;
            for (SizeType i = 0; i < fullWords; ++i) { total += PopCount(words[i]); }
            if (remainder != 0)
            {
                const UInt64 mask = (1ull << remainder) - 1ull;
                total += PopCount(words[fullWords] & mask);
            }
            return total;
        }

        /// <summary>统计下标小于 bitIndex 的置位数（Rank 查询）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">上界下标，超过 bitCount 时按 bitCount 处理。</param>
        /// <returns>[0, min(bitIndex, bitCount)) 内置位个数。</returns>
        [[nodiscard]] static SizeType Rank(const UInt64* words, SizeType bitCount,
                                             SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitCount == 0 || bitIndex == 0) { return 0; }
            if (bitIndex > bitCount) { bitIndex = bitCount; }
            const SizeType fullWords = bitIndex / 64;
            const SizeType remainder = bitIndex % 64;
            SizeType total = 0;
            for (SizeType i = 0; i < fullWords; ++i) { total += PopCount(words[i]); }
            if (remainder != 0)
            {
                const UInt64 mask = (1ull << remainder) - 1ull;
                total += PopCount(words[fullWords] & mask);
            }
            return total;
        }

        /// <summary>选择第 order 个置位（从 0 开始）的下标。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="order">置位序号，从 0 开始。</param>
        /// <returns>对应位下标；不存在返回 bitCount。</returns>
        [[nodiscard]] static SizeType Select(const UInt64* words, SizeType bitCount,
                                               SizeType order) noexcept
        {
            if (words == nullptr || bitCount == 0) { return bitCount; }
            SizeType remaining = order;
            const SizeType wordCount = (bitCount + 63) / 64;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                UInt64 value = words[w];
                if (w + 1 == wordCount && (bitCount % 64) != 0)
                {
                    value &= (1ull << (bitCount % 64)) - 1ull;
                }
                const SizeType bits = PopCount(value);
                if (remaining >= bits)
                {
                    remaining -= bits;
                    continue;
                }
                SizeType pos = w * 64;
                while (value != 0)
                {
                    if ((value & 1ull) != 0)
                    {
                        if (remaining == 0) { return pos; }
                        --remaining;
                    }
                    value >>= 1;
                    ++pos;
                }
            }
            return bitCount;
        }

    private:
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            SizeType count = 0;
            while (value != 0)
            {
                value &= value - 1ull;
                ++count;
            }
            return count;
        }
    };
}  // namespace ASL::Collections

// ---- 合并自 Collections/BitCountWordsFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>字级批量位计数与前缀叠加。</summary>
    /// <remarks>
    /// 逐字 popcount 后累加；另提供"按累计和写出"的变体，
    /// 让基数树/位图索引一次遍历就能得到每个字的累计置位数。
    /// </remarks>
    class BitCountWords final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitCountWords() = delete;
        /// <summary>统计 64 位字数组中 1 的个数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static UInt64 Count(const UInt64* words, SizeType count) noexcept
        {
            if (words == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += PopCount(words[i]);
            }
            return total;
        }
        /// <summary>统计前 prefixWords 个字的置位数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        /// <param name="prefixWords">前缀字数。</param>
        /// <returns>前缀内的置位数。</returns>
        [[nodiscard]] static UInt64 CountPrefix(const UInt64* words, SizeType count,
                                                SizeType prefixWords) noexcept
        {
            if (words == nullptr) { return 0; }
            if (prefixWords > count) { prefixWords = count; }
            return Count(words, prefixWords);
        }
        /// <summary>写出每个字之后的累计置位数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        /// <param name="prefixSums">输出数组，长度不小于 count。</param>
        /// <returns>总置位数。</returns>
        static UInt64 PrefixSums(const UInt64* words, SizeType count, UInt64* prefixSums) noexcept
        {
            if (words == nullptr || prefixSums == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += PopCount(words[i]);
                prefixSums[i] = total;
            }
            return total;
        }
        /// <summary>按累计置位数定位第 index 个 1 所在的字。</summary>
        /// <param name="prefixSums">累计置位数数组。</param>
        /// <param name="count">字数。</param>
        /// <param name="index">0 基序号。</param>
        /// <returns>字下标；越界返回 count。</returns>
        [[nodiscard]] static SizeType LocateWord(const UInt64* prefixSums, SizeType count,
                                                 UInt64 index) noexcept
        {
            if (prefixSums == nullptr) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (prefixSums[middle] <= index) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
    private:
        /// <summary>SWAR 位计数。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static UInt32 PopCount(UInt64 value) noexcept
        {
            value -= (value >> 1) & 0x5555555555555555ull;
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<UInt32>((value * 0x0101010101010101ull) >> 56);
        }
    };
}

// ---- 合并自 Collections/BitSetUnionFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>字级位图集合运算。</summary>
    /// <remarks>
    /// 并/交/差/异或都按 64 位字处理，最后一字之外不做掩码裁剪，
    /// 因此调用方应保证末尾多余位已清零；对大规模位图可省去逐位判断。
    /// </remarks>
    class BitSetUnion final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSetUnion() = delete;
        /// <summary>并集。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType Or(const UInt64* left, const UInt64* right, SizeType words,
                           UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 0);
        }
        /// <summary>交集。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType And(const UInt64* left, const UInt64* right, SizeType words,
                            UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 1);
        }
        /// <summary>差集（left &amp; ~right）。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType AndNot(const UInt64* left, const UInt64* right, SizeType words,
                               UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 2);
        }
        /// <summary>异或。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出位图。</param>
        /// <returns>写入的字数。</returns>
        static SizeType Xor(const UInt64* left, const UInt64* right, SizeType words,
                            UInt64* output) noexcept
        {
            return Apply(left, right, words, output, 3);
        }
        /// <summary>把右位图并入左位图。</summary>
        /// <param name="target">目标位图（就地修改）。</param>
        /// <param name="source">来源位图。</param>
        /// <param name="words">字数。</param>
        /// <returns>写入的字数。</returns>
        static SizeType OrInPlace(UInt64* target, const UInt64* source, SizeType words) noexcept
        {
            if (target == nullptr || source == nullptr) { return 0; }
            for (SizeType i = 0; i < words; ++i) { target[i] |= source[i]; }
            return words;
        }
        /// <summary>判断交集是否为空。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <returns>无交集返回 true。</returns>
        [[nodiscard]] static bool Intersects(const UInt64* left, const UInt64* right,
                                             SizeType words) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            for (SizeType i = 0; i < words; ++i)
            {
                if ((left[i] & right[i]) != 0) { return true; }
            }
            return false;
        }
    private:
        /// <summary>按运算码批量处理。</summary>
        /// <param name="left">左位图。</param>
        /// <param name="right">右位图。</param>
        /// <param name="words">字数。</param>
        /// <param name="output">输出。</param>
        /// <param name="op">0 或、1 与、2 差、3 异或。</param>
        /// <returns>写入的字数。</returns>
        static SizeType Apply(const UInt64* left, const UInt64* right, SizeType words,
                              UInt64* output, int op) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < words; ++i)
            {
                switch (op)
                {
                case 0: output[i] = left[i] | right[i]; break;
                case 1: output[i] = left[i] & right[i]; break;
                case 2: output[i] = left[i] & ~right[i]; break;
                default: output[i] = left[i] ^ right[i]; break;
                }
            }
            return words;
        }
    };
}

// ---- 合并自 Collections/DedupAdjacentFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>已排序/连续重复序列的相邻去重（就地）。</summary>
    /// <remarks>
    /// 读写下标分离，单遍完成；与"先去重再排序"相比省一次排序，
    /// 适用于已经有序或只关心连续重复的数据（如时间序列快照）。
    /// </remarks>
    class DedupAdjacent final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DedupAdjacent() = delete;
        /// <summary>就地去除相邻重复，返回新长度。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数。</returns>
        static SizeType Compact(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType written = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[written - 1]) { data[written++] = data[i]; }
            }
            return written;
        }
        /// <summary>统计去重后的长度（不修改数组）。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的长度。</returns>
        [[nodiscard]] static SizeType CountUnique(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType unique = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[i - 1]) { ++unique; }
            }
            return unique;
        }
        /// <summary>判断是否已无相邻重复。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>无相邻重复返回 true。</returns>
        [[nodiscard]] static bool IsDeduplicated(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] == data[i - 1]) { return false; }
            }
            return true;
        }
        /// <summary>统计最长重复段长度。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长重复段长度（全不重复返回 1）。</returns>
        [[nodiscard]] static SizeType LongestRepeat(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] == data[i - 1])
                {
                    ++current;
                    if (current > best) { best = current; }
                }
                else
                {
                    current = 1;
                }
            }
            return best;
        }
    };
}

// ---- 合并自 Collections/HeapPushPopFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>大顶堆的"替换根"与"压入即弹出"。</summary>
    /// <remarks>
    /// 先弹出再压入会做两次调整；这里把新值放在根上直接下沉一次，
    /// 对 Top-K 场景（固定容量堆）可省掉一半的调整开销。
    /// </remarks>
    class HeapPushPop final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapPushPop() = delete;
        /// <summary>替换堆顶（要求已是合法大顶堆）。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">新值。</param>
        /// <returns>被替换掉的旧堆顶；空堆返回传入值。</returns>
        static Int32 ReplaceRoot(Int32* heap, SizeType count, Int32 value) noexcept
        {
            if (heap == nullptr || count == 0) { return value; }
            const Int32 previous = heap[0];
            heap[0] = value;
            SizeType hole = 0;
            while (true)
            {
                const SizeType left = hole * 2 + 1;
                if (left >= count) { break; }
                SizeType larger = left;
                const SizeType right = left + 1;
                if (right < count && heap[right] > heap[left]) { larger = right; }
                if (heap[larger] <= heap[hole]) { break; }
                const Int32 temporary = heap[hole];
                heap[hole] = heap[larger];
                heap[larger] = temporary;
                hole = larger;
            }
            return previous;
        }
        /// <summary>压入新值并弹出最大者（容量固定）。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">元素个数（容量）。</param>
        /// <param name="value">要压入的值。</param>
        /// <param name="popped">输出被弹出的最大值。</param>
        /// <returns>成功返回 true；堆未满时不会弹出。</returns>
        static bool PushPop(Int32* heap, SizeType count, Int32 value, Int32& popped) noexcept
        {
            popped = value;
            if (heap == nullptr || count == 0) { return false; }
            if (value >= heap[0])
            {
                popped = value;
                return false;
            }
            popped = heap[0];
            heap[0] = value;
            SizeType hole = 0;
            while (true)
            {
                const SizeType left = hole * 2 + 1;
                if (left >= count) { break; }
                SizeType larger = left;
                const SizeType right = left + 1;
                if (right < count && heap[right] > heap[left]) { larger = right; }
                if (heap[larger] <= heap[hole]) { break; }
                const Int32 temporary = heap[hole];
                heap[hole] = heap[larger];
                heap[larger] = temporary;
                hole = larger;
            }
            return true;
        }
        /// <summary>校验大顶堆性质。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* heap, SizeType count) noexcept
        {
            if (heap == nullptr) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (heap[(i - 1) / 2] < heap[i]) { return false; }
            }
            return true;
        }
    };
}

// ---- 合并自 Collections/NextSetBitFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>位图中下一个置位/清零下标的定位。</summary>
    /// <remarks>
    /// 先整字判断再定位字内位，稀疏位图的遍历代价与置位数成正比，
    /// 而不是与位宽成正比。
    /// </remarks>
    class NextSetBit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextSetBit() = delete;
        /// <summary>查找从 start 起（含）的下一个置位下标。</summary>
        /// <param name="words">64 位字数组（小端位序）。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="start">起始位下标。</param>
        /// <returns>置位下标；没有则返回 wordCount*64。</returns>
        [[nodiscard]] static SizeType NextSet(const UInt64* words, SizeType wordCount,
                                              SizeType start) noexcept
        {
            if (words == nullptr) { return wordCount * 64; }
            const SizeType total = wordCount * 64;
            if (start >= total) { return total; }
            SizeType wordIndex = start / 64;
            UInt64 word = words[wordIndex] & (~static_cast<UInt64>(0) << (start % 64));
            while (true)
            {
                if (word != 0) { return wordIndex * 64 + TrailingZeros(word); }
                ++wordIndex;
                if (wordIndex >= wordCount) { return total; }
                word = words[wordIndex];
            }
        }
        /// <summary>统计区间 [begin, end) 内的置位数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="end">结束位下标（不含）。</param>
        /// <returns>区间内置位数。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt64* words, SizeType wordCount,
                                                 SizeType begin, SizeType end) noexcept
        {
            if (words == nullptr) { return 0; }
            const SizeType total = wordCount * 64;
            if (begin >= end || begin >= total) { return 0; }
            if (end > total) { end = total; }
            SizeType count = 0;
            SizeType wordIndex = begin / 64;
            while (wordIndex * 64 < end)
            {
                const SizeType wordBegin = wordIndex * 64;
                UInt64 word = words[wordIndex];
                if (wordBegin < begin) { word &= ~static_cast<UInt64>(0) << (begin - wordBegin); }
                if (wordBegin + 64 > end)
                {
                    const SizeType keep = end - wordBegin;
                    word &= (static_cast<UInt64>(1) << keep) - 1;
                }
                count += PopCount(word);
                ++wordIndex;
            }
            return count;
        }
    private:
        /// <summary>尾随零计数（0 返回 64）。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>尾随零个数。</returns>
        [[nodiscard]] static SizeType TrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0)
            {
                value >>= 1;
                ++count;
            }
            return count;
        }
        /// <summary>SWAR 位计数。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            value -= (value >> 1) & 0x5555555555555555ull;
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }
    };
}

// ---- 合并自 Collections/RangeAccumulateFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>差分数组：多区间累加后一次性还原。</summary>
    /// <remarks>
    /// 每个区间只改两个位置（起点加、终点减），最后做一次前缀和；
    /// k 个区间 + n 个元素的代价是 O(n+k)，远优于逐区间遍历的 O(nk)。
    /// </remarks>
    class RangeAccumulate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeAccumulate() = delete;
        /// <summary>清空差分数组。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        static void Clear(Int64* diff, SizeType count) noexcept
        {
            if (diff == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { diff[i] = 0; }
        }
        /// <summary>在 [begin, end) 上加 delta。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">起点（含）。</param>
        /// <param name="end">终点（不含）。</param>
        /// <param name="delta">增量。</param>
        /// <returns>修改的位置数。</returns>
        static SizeType AddRange(Int64* diff, SizeType count, SizeType begin, SizeType end,
                                 Int64 delta) noexcept
        {
            if (diff == nullptr || begin >= end || begin >= count) { return 0; }
            diff[begin] += delta;
            SizeType changes = 1;
            if (end < count)
            {
                diff[end] -= delta;
                ++changes;
            }
            return changes;
        }
        /// <summary>由差分数组还原值数组。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="values">输出值数组。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType PrefixSum(const Int64* diff, SizeType count, Int64* values) noexcept
        {
            if (diff == nullptr || values == nullptr) { return 0; }
            Int64 running = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                running += diff[i];
                values[i] = running;
            }
            return count;
        }
        /// <summary>取还原后数组的最大值。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大值；空数组返回 0。</returns>
        [[nodiscard]] static Int64 MaxValue(const Int64* diff, SizeType count) noexcept
        {
            if (diff == nullptr || count == 0) { return 0; }
            Int64 running = 0;
            Int64 best = 0;
            bool first = true;
            for (SizeType i = 0; i < count; ++i)
            {
                running += diff[i];
                if (first || running > best)
                {
                    best = running;
                    first = false;
                }
            }
            return best;
        }
        /// <summary>取还原后数组的最小值。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小值；空数组返回 0。</returns>
        [[nodiscard]] static Int64 MinValue(const Int64* diff, SizeType count) noexcept
        {
            if (diff == nullptr || count == 0) { return 0; }
            Int64 running = 0;
            Int64 best = 0;
            bool first = true;
            for (SizeType i = 0; i < count; ++i)
            {
                running += diff[i];
                if (first || running < best)
                {
                    best = running;
                    first = false;
                }
            }
            return best;
        }
    };
}

// ---- 合并自 Collections/RankIndexFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>位图的秩（rank）与选择（select）索引。</summary>
    /// <remarks>
    /// 每 64 字（4096 位）记一个累计数，rank 先取块累计再数块内字，
    /// 因此单次查询最多 64 次字级操作；select 用块累计做二分再线性定位。
    /// </remarks>
    class RankIndex final
    {
    public:
        /// <summary>每块的字节数（64 字 = 512 字节 = 4096 位）。</summary>
        static constexpr SizeType BlockWords = 64;
        /// <summary>静态类，禁止实例化。</summary>
        RankIndex() = delete;
        /// <summary>构建块累计数组。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="blocks">输出块累计（每块之前的置位总数）。</param>
        /// <param name="blockCapacity">块数组容量。</param>
        /// <returns>块数。</returns>
        static SizeType Build(const UInt64* words, SizeType wordCount, SizeType* blocks,
                              SizeType blockCapacity) noexcept
        {
            if (words == nullptr || blocks == nullptr || blockCapacity == 0) { return 0; }
            SizeType total = 0;
            SizeType block = 0;
            for (SizeType i = 0; i < wordCount; i += BlockWords)
            {
                if (block >= blockCapacity) { break; }
                blocks[block++] = total;
                const SizeType end = (i + BlockWords < wordCount) ? i + BlockWords : wordCount;
                for (SizeType w = i; w < end; ++w) { total += PopCount(words[w]); }
            }
            return block;
        }
        /// <summary>查询 [0, index) 内 1 的个数。</summary>
        /// <param name="words">位图。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="blocks">块累计。</param>
        /// <param name="blockCount">块数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>秩；越界按边界截断。</returns>
        [[nodiscard]] static SizeType Rank(const UInt64* words, SizeType wordCount,
                                           const SizeType* blocks, SizeType blockCount,
                                           SizeType index) noexcept
        {
            if (words == nullptr || blocks == nullptr || wordCount == 0) { return 0; }
            const SizeType limit = wordCount * 64;
            if (index > limit) { index = limit; }
            const SizeType block = index / (BlockWords * 64);
            const SizeType useBlock = block < blockCount ? block : blockCount - 1;
            SizeType total = blocks[useBlock];
            SizeType begin = useBlock * BlockWords;
            if (begin > wordCount) { begin = wordCount; }
            const SizeType targetWord = index / 64;
            for (SizeType w = begin; w < targetWord && w < wordCount; ++w)
            {
                total += PopCount(words[w]);
            }
            const SizeType remainder = index % 64;
            if (remainder != 0 && targetWord < wordCount)
            {
                const UInt64 mask = (static_cast<UInt64>(1) << remainder) - 1ull;
                total += PopCount(words[targetWord] & mask);
            }
            return total;
        }
        /// <summary>定位第 k 个 1 的下标。</summary>
        /// <param name="words">位图。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="blocks">块累计。</param>
        /// <param name="blockCount">块数。</param>
        /// <param name="k">0 基序号。</param>
        /// <returns>位下标；不存在返回 wordCount*64。</returns>
        [[nodiscard]] static SizeType Select(const UInt64* words, SizeType wordCount,
                                             const SizeType* blocks, SizeType blockCount,
                                             SizeType k) noexcept
        {
            if (words == nullptr || blocks == nullptr || wordCount == 0) { return wordCount * 64; }
            SizeType block = 0;
            while (block + 1 < blockCount && blocks[block + 1] <= k) { ++block; }
            SizeType remaining = k - blocks[block];
            SizeType begin = block * BlockWords;
            const SizeType end = (begin + BlockWords < wordCount) ? begin + BlockWords : wordCount;
            for (SizeType w = begin; w < end; ++w)
            {
                const SizeType count = PopCount(words[w]);
                if (remaining >= count)
                {
                    remaining -= count;
                    continue;
                }
                SizeType bit = 0;
                while (bit < 64)
                {
                    if (((words[w] >> bit) & 1ull) != 0)
                    {
                        if (remaining == 0) { return w * 64 + bit; }
                        --remaining;
                    }
                    ++bit;
                }
            }
            return wordCount * 64;
        }
    private:
        /// <summary>SWAR 位计数。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            value -= (value >> 1) & 0x5555555555555555ull;
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }
    };
}

// ---- 合并自 Collections/SiftHoleFast.h（已移除 Fast 后缀）----
namespace ASL::Collections
{
    /// <summary>二叉堆的挖洞式调整（减少数据交换）。</summary>
    /// <remarks>
    /// 常规实现每层做一次 swap（三次移动）；挖洞法把待调整元素暂存，
    /// 每层只把子节点上移一次，最后一次性落位，移动次数降为约 1/3。
    /// </remarks>
    class SiftHole final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftHole() = delete;
        /// <summary>大顶堆下沉。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">待下沉下标。</param>
        /// <returns>最终落位下标。</returns>
        static SizeType SiftDown(Int32* data, SizeType count, SizeType index) noexcept
        {
            if (data == nullptr || index >= count) { return index; }
            const Int32 value = data[index];
            SizeType hole = index;
            while (true)
            {
                const SizeType left = hole * 2 + 1;
                if (left >= count) { break; }
                SizeType larger = left;
                const SizeType right = left + 1;
                if (right < count && data[right] > data[left]) { larger = right; }
                if (data[larger] <= value) { break; }
                data[hole] = data[larger];
                hole = larger;
            }
            data[hole] = value;
            return hole;
        }
        /// <summary>大顶堆上浮。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">待上浮下标。</param>
        /// <returns>最终落位下标。</returns>
        static SizeType SiftUp(Int32* data, SizeType count, SizeType index) noexcept
        {
            if (data == nullptr || index >= count) { return index; }
            const Int32 value = data[index];
            SizeType hole = index;
            while (hole > 0)
            {
                const SizeType parent = (hole - 1) / 2;
                if (data[parent] >= value) { break; }
                data[hole] = data[parent];
                hole = parent;
            }
            data[hole] = value;
            return hole;
        }
        /// <summary>自底向上建堆。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下沉次数。</returns>
        static SizeType MakeHeap(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType operations = 0;
            for (SizeType index = count / 2; index > 0; --index)
            {
                SiftDown(data, count, index - 1);
                ++operations;
            }
            return operations;
        }
        /// <summary>校验数组是否满足大顶堆性质。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                const SizeType parent = (index - 1) / 2;
                if (data[parent] < data[index]) { return false; }
            }
            return true;
        }
    };
}
