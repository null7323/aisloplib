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
