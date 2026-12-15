#pragma once

// ============================================================================
//  ASL/Algorithms/ExactCover.h
//  ExactCover —— 精确覆盖（Knuth Algorithm X + Dancing Links / DLX）
//                附带数独、N 皇后两个建模封装
//
//  问题定义
//  --------------------------------------------------------------------------
//  给定一个 0-1 矩阵（行 = 候选集合，列 = 必须被覆盖的元素），求一个行子集，
//  使每一列恰好被其中一行包含一次。列可以声明为「次级列」，语义放宽成至多被
//  包含一次（可以完全不被选中）。典型实例：数独（324 列 / 729 行）、N 皇后、
//  多联骨牌平铺、精确覆盖形式的 SAT、图着色、排班与组合设计。
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  本库已有 Search.h（线性 / 二分查找）、GraphAlgorithms.h（BFS / DFS / 二分
//  匹配）、Algorithm.h（通用算法骨架），Mathematics 下也有线性规划与分支定界，
//  但没有任何「精确覆盖」求解器：
//    * 二分匹配只回答「能否配对 / 最多配多少」，表达不了「每列恰好一次」这种
//      多维约束（数独的四组约束、平铺问题的「每个格子恰好一块」）；
//    * 线性规划 / 分支定界得到的是浮点意义下的近似解，取整后既可能不可行也
//      可能不最优，拿不到「精确」保证，且通用搜索器没有 DLX 的 O(1) 覆盖 / 回退；
//    * 常见的手写「位集 + 全量状态复制」回溯在每一步都要重扫矩阵，数独级实例
//      （729 行 × 324 列）上比 DLX 慢一到两个数量级。
//  所以这里补上 Knuth 1990 年提出的 Dancing Links：双向十字循环链表把覆盖与
//  回退都做成 O(1) 的指针翻转，配合 S 启发（每次挑 1 的个数最少的列）与死列
//  剪枝，即可在纯整数、热路径零分配的条件下跑完上述实例。
//
//  实现选择
//  --------------------------------------------------------------------------
//  * 节点全部放在一块连续 arena（Collections::List<DlxNode>）里，彼此用**下标**
//    而不是指针相连：一次预分配完成后就没有 per-node 分配；下标比指针省一半
//    内存（4 字节 vs 8 字节），同一行的节点在 arena 里也相邻，缓存局部性更好；
//    而且 arena 扩容不影响下标，天然免疫重分配导致的指针失效。
//  * 列头节点本身也是 arena 里的节点（下标 = 1 + 列号），根节点固定为下标 0；
//    水平环的顺序就是列号顺序，垂直环的顺序就是 AddRow 的调用顺序。
//  * CoverColumn / UncoverColumn 严格互为逆操作（回退时遍历方向与覆盖时相反），
//    因此一次搜索结束后矩阵结构与搜索前完全一致，同一个对象可以反复求解。
//  * 触到节点上限时逐层回退再返回，不会把结构留在半覆盖状态。
//
//  确定性（同一输入必定给出同一结果）
//  --------------------------------------------------------------------------
//  * 列的顺序 = 列号顺序：主列 0..P-1 在根节点水平环上排在前，次级列随后；
//  * S 启发选列的平局规则：1 的个数相同时取**列号最小**的那一列（扫描时用严格
//    小于比较，并列不会被后出现的列替换）；
//  * 行顺序 = AddRow 的调用顺序（新节点追加到列的尾部而不是头部），所以某列
//    垂直环上的遍历顺序就是行号从小到大的顺序；
//  * 三者叠加后，Solve() 返回的是「最小列号优先 + 最小行号优先」意义下的第一个
//    解。与把新行插到列头的 Knuth 原始写法相比，选中的具体解可能不同，但同一台
//    机器上同一输入的输出恒定。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 列数 = 主列数 + 次级列数；行数、列数、arena 节点数都必须落在 Int32 能表示
//    的非负范围内（节点数将越过 2^31-1 时 AddRow 返回 -1）；
//  * 行内列号必须互不相同且落在 [0, ColumnCount())，空行被拒绝（返回 -1）；
//  * 递归深度 = 解包含的行数，深解（几万行的稀疏覆盖）会消耗同量级栈帧；默认
//    8 MB 栈下约可容纳十万层；
//  * 单线程：搜索状态（当前路径、已找到的解）是对象成员，并发求解请各自持有
//    对象或自行加锁。
//
//  失败语义
//  --------------------------------------------------------------------------
//  不抛异常。输入非法时 AddRow 返回 -1（该行被忽略，矩阵不变）；求解失败通过
//  ExactCoverResult::Solved == false 表达，无解与「被节点上限中止」用 Aborted
//  区分；Enumerate / CountSolutions 的非法参数（limit < 1）按「不做事」处理。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <initializer_list>
#include <utility>

namespace ASL::Algorithms
{
    /// <summary>
    /// 精确覆盖的求解结果：是否成功、选中的行、搜索代价与中止标志。
    /// </summary>
    /// <remarks>
    /// 无解时 Solved 为 false 且 SelectedRows 为空；被节点上限打断时额外把
    /// Aborted 置为 true，此时 Solved 同样为 false（不返回部分解）。
    /// </remarks>
    struct ExactCoverResult final
    {
        /// <summary>是否求出了一个解；被节点上限中止时必为 false。</summary>
        bool Solved = false;

        /// <summary>选中的行下标，按输入顺序（AddRow 的调用顺序）升序排列。</summary>
        /// <remarks>
        /// 空覆盖（没有主列需要覆盖）也会给出一个 Solved 为 true、本字段为空的
        /// 结果，因为「一行都不选」正是那个唯一解。未求解或失败时本字段为空。
        /// </remarks>
        Collections::List<Int32> SelectedRows;

        /// <summary>记录本结果时的累计覆盖代价：摘除一个链表节点计 1。</summary>
        /// <remarks>
        /// 只在正向（CoverColumn）累加，回退不重复计量，因此它单调反映实际推进
        /// 量；Enumerate 返回的多个结果按发现顺序递增，可用来比较「解离搜索根
        /// 有多远」。
        /// </remarks>
        Int64 NodesExplored = 0;

        /// <summary>记录本结果时的累计搜索步数：进入搜索递归（搜索树结点）的次数。</summary>
        Int64 SearchSteps = 0;

        /// <summary>是否因节点上限被打断；为 true 时 Solved 必为 false。</summary>
        bool Aborted = false;
    };

    /// <summary>
    /// 精确覆盖求解器：Algorithm X + Dancing Links，支持主列 / 次级列与节点上限。
    /// </summary>
    /// <remarks>
    /// 典型用法：构造时给出主列数 → 逐行调用 AddRow 声明该行覆盖哪些列 →
    /// 调用 Solve / SolveBest / Enumerate / CountSolutions。列号是
    /// [0, ColumnCount()) 内的连续下标，行号就是 AddRow 的调用顺序。同一个对象
    /// 可以被反复求解（每次搜索前内部结构都会完全复位），但不可并发使用。
    /// </remarks>
    class ExactCover final
    {
    public:
        /// <summary>DLX 节点：双向十字循环链表里的一格，全部用 arena 下标互连。</summary>
        /// <remarks>
        /// 对外公开是为了便于在调试器里查看链表状态与统计内存占用；字段由
        /// ExactCover 自己维护，外部改动会破坏覆盖关系并使求解结果未定义。
        /// </remarks>
        struct DlxNode final
        {
            /// <summary>水平环上的左邻居下标。</summary>
            Int32 Left = 0;

            /// <summary>水平环上的右邻居下标。</summary>
            Int32 Right = 0;

            /// <summary>垂直环上的上邻居下标。</summary>
            Int32 Up = 0;

            /// <summary>垂直环上的下邻居下标。</summary>
            Int32 Down = 0;

            /// <summary>所属列头节点的下标；列头节点指向自己。</summary>
            Int32 Column = 0;

            /// <summary>所在行号；列头与根节点为 -1。</summary>
            Int32 Row = -1;

            /// <summary>该列当前的节点个数；仅列头节点有效。</summary>
            Int32 Size = 0;

            /// <summary>是否次级列；仅列头节点有效，1 表示次级列。</summary>
            Int32 Secondary = 0;
        };

        /// <summary>构造一个只含主列的精确覆盖实例。</summary>
        /// <param name="columnCount">主列个数，主列号即 [0, columnCount)；负数按 0 处理。</param>
        /// <remarks>
        /// 主列必须各被覆盖恰好一次；次级列（见 AddSecondaryColumn）只需至多一次。
        /// 构造之后只能通过 AddSecondaryColumn 继续增加次级列，主列数不再变化。
        /// </remarks>
        explicit ExactCover(Int32 columnCount)
        {
            if (columnCount < 0)
            {
                columnCount = 0;
            }

            // 根节点：水平环的哨兵，垂直环上只有它自己。
            DlxNode root{};
            root.Column = 0;
            root.Row = -1;
            nodes_.Add(root);

            nodes_.Reserve(static_cast<SizeType>(columnCount) + 1);
            for (Int32 index = 0; index < columnCount; ++index)
            {
                AppendColumnHeader(false);
            }

            primaryCount_ = columnCount;
            marks_.Resize(static_cast<SizeType>(columnTotal_), 0);
        }

        /// <summary>追加一个次级列（该列至多被覆盖一次，可以完全不被覆盖）。</summary>
        /// <returns>新列的下标，等于追加前的 ColumnCount()；此后 ColumnCount() 加一。</returns>
        /// <remarks>
        /// 次级列表达「互斥但不必填满」的约束：N 皇后里「某一列 / 某条斜线至多
        /// 一个皇后」、数独里「某行某数字只能出现一次」都属于这一类。搜索时只会
        /// 主动挑选主列；次级列不会被选为目标列，但一旦某行被选中，它的次级列
        /// 仍会被覆盖，从而把冲突行从候选集中摘掉。
        ///
        /// 请在引用该列号的 AddRow 之前调用（列号必须先存在，引用不存在的列会
        /// 返回 -1）。追加只是把新列头接到水平环尾部，所以即使在已有行之后再
        /// 追加，也不会破坏「主列在前、次级列在后」的顺序。
        /// </remarks>
        Int32 AddSecondaryColumn()
        {
            const Int32 column = columnTotal_;
            AppendColumnHeader(true);
            marks_.Resize(static_cast<SizeType>(columnTotal_), 0);
            return column;
        }

        /// <summary>追加一行，声明该行覆盖了哪些列。</summary>
        /// <param name="columns">
        /// 该行覆盖的列号列表；列号必须互不相同且落在 [0, ColumnCount()) 内，
        /// 列表不可为空。
        /// </param>
        /// <returns>成功返回该行的行号（从 0 开始，等于调用前的 RowCount()），非法输入返回 -1。</returns>
        /// <remarks>
        /// 列号越界、行内出现重复列、空行、或 arena 节点数即将越过 Int32 上限时，
        /// 不做任何修改并返回 -1（矩阵保持调用前的状态）。行内列号的先后顺序不
        /// 影响语义，但按升序传入更易读，也让垂直环的遍历顺序更好预测。
        /// </remarks>
        [[nodiscard]] Int32 AddRow(const Collections::List<Int32>& columns)
        {
            const SizeType count = columns.Count();
            if (count == 0)
            {
                return -1;
            }

            if (nodes_.Count() + count + 2 > static_cast<SizeType>(0x7FFFFFFF))
            {
                return -1;
            }

            // 第一遍只校验：用时间戳数组在 O(行长) 内查出重复列与越界列，
            // 校验不通过就直接返回，绝不留下半行节点。
            BeginMarkEpoch();
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 column = columns[index];
                if (column < 0 || column >= columnTotal_)
                {
                    return -1;
                }
                if (marks_[static_cast<SizeType>(column)] == markEpoch_)
                {
                    return -1;
                }
                marks_[static_cast<SizeType>(column)] = markEpoch_;
            }

            EnsureArena(nodes_.Count() + count);

            const Int32 first = static_cast<Int32>(nodes_.Count());
            const Int32 last = first + static_cast<Int32>(count) - 1;
            const Int32 rowIndex = rowCount_;

            // 第二步：把这一行的节点连续追加进 arena，此时只填列归属与行号。
            for (SizeType index = 0; index < count; ++index)
            {
                DlxNode node{};
                node.Column = 1 + columns[index];
                node.Row = rowIndex;
                nodes_.Add(node);
            }

            // 第三步：把这一行的节点串成水平环（首尾相接）。
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 node = first + static_cast<Int32>(index);
                DlxNode& current = NodeAt(node);
                current.Left = (index == 0) ? last : node - 1;
                current.Right = (index + 1 == count) ? first : node + 1;
            }

            // 第四步：逐个插到所属列垂直环的尾部（列头之前），使列内行序等于行号
            // 升序；顺带把列大小加一。
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 node = first + static_cast<Int32>(index);
                const Int32 header = NodeAt(node).Column;
                const Int32 tail = NodeAt(header).Up;

                NodeAt(node).Up = tail;
                NodeAt(node).Down = header;
                NodeAt(tail).Down = node;
                NodeAt(header).Up = node;
                ++NodeAt(header).Size;
            }

            ++rowCount_;
            return rowIndex;
        }

        /// <summary>用花括号列表追加一行，语义与接受 List 的重载完全相同。</summary>
        /// <param name="columns">该行覆盖的列号列表。</param>
        /// <returns>成功返回行号，非法输入返回 -1。</returns>
        [[nodiscard]] Int32 AddRow(std::initializer_list<Int32> columns)
        {
            Collections::List<Int32> buffer;
            buffer.Reserve(columns.size());
            for (const Int32 column : columns)
            {
                buffer.Add(column);
            }
            return AddRow(buffer);
        }

        /// <summary>求第一个解（列 / 行优先顺序见文件头的「确定性」小节）。</summary>
        /// <returns>
        /// Solved 为 true 时 SelectedRows 给出一个解；无解时 Solved 为 false；
        /// 触及节点上限时 Aborted 为 true 且 Solved 为 false。
        /// </returns>
        [[nodiscard]] ExactCoverResult Solve()
        {
            RunSearch(1, true);
            return BuildResult(0);
        }

        /// <summary>在前 maxSolutions 个解里挑行数最少的那个（并列时取最先找到的）。</summary>
        /// <param name="maxSolutions">
        /// 最多枚举多少个解后停止；小于 1 时按 1 处理，即退化成 Solve。
        /// </param>
        /// <returns>
        /// SelectedRows 为行数最少的那个解；无解时 Solved 为 false；触及节点上限时
        /// Aborted 为 true 且 Solved 为 false。
        /// </returns>
        /// <remarks>
        /// 这是「在已枚举的解集合里取最小基数」，不是分支定界意义上的全局最优：
        /// 只有当 maxSolutions 大到覆盖全部解时，返回值才是真正的最小行数解。
        /// 代价随 maxSolutions 近似线性增长，请按实例规模取舍。
        /// </remarks>
        [[nodiscard]] ExactCoverResult SolveBest(Int32 maxSolutions)
        {
            const Int64 limit = (maxSolutions < 1) ? 1 : static_cast<Int64>(maxSolutions);
            RunSearch(limit, true);

            if (aborted_)
            {
                return BuildResult(solutions_.Count());
            }

            SizeType bestIndex = solutions_.Count();
            SizeType bestSize = 0;
            for (SizeType index = 0; index < solutions_.Count(); ++index)
            {
                const SizeType size = solutions_[index].SelectedRows.Count();
                if (bestIndex == solutions_.Count() || size < bestSize)
                {
                    bestIndex = index;
                    bestSize = size;
                }
            }

            return BuildResult(bestIndex);
        }

        /// <summary>枚举至多 limit 个互不相同的解。</summary>
        /// <param name="limit">最多返回多少个解；小于 1 时不启动搜索，直接返回空表。</param>
        /// <returns>解列表，顺序即搜索发现顺序，元素之间保证互不相同。</returns>
        /// <remarks>
        /// DLX 的每个解集在搜索树上只对应一条路径，本身不会重复；这里仍然用
        /// 「行集合哈希 + 全量比较」的哈希表再筛一遍，避免任何结构缺陷把重复解
        /// 泄漏给调用方。哈希表的装载因子保持在 0.5 以下，均摊 O(1)。
        ///
        /// 若被节点上限打断，返回的是中止前已经找到的完整解（这些解本身都成立，
        /// 各自的 Aborted 仍为 false）；本次枚举是否完整请用 WasAborted() 判断。
        /// </remarks>
        [[nodiscard]] Collections::List<ExactCoverResult> Enumerate(Int32 limit)
        {
            Collections::List<ExactCoverResult> results;
            if (limit < 1)
            {
                return results;
            }

            RunSearch(static_cast<Int64>(limit), true);
            results.Reserve(solutions_.Count());

            SizeType bucketCount = 64;
            Collections::List<Int32> heads;
            Collections::List<Int32> nexts;
            heads.Resize(bucketCount, -1);

            for (SizeType index = 0; index < solutions_.Count(); ++index)
            {
                const Collections::List<Int32>& rows = solutions_[index].SelectedRows;
                SizeType bucket = static_cast<SizeType>(HashRows(rows)) & (bucketCount - 1);

                bool duplicate = false;
                for (Int32 slot = heads[bucket]; slot >= 0;
                     slot = nexts[static_cast<SizeType>(slot)])
                {
                    if (SameRows(results[static_cast<SizeType>(slot)].SelectedRows, rows))
                    {
                        duplicate = true;
                        break;
                    }
                }

                if (duplicate)
                {
                    continue;
                }

                results.Add(solutions_[index]);
                nexts.Add(heads[bucket]);
                heads[bucket] = static_cast<Int32>(results.Count() - 1);

                if (results.Count() > bucketCount / 2)
                {
                    bucketCount *= 2;
                    heads.Clear();
                    heads.Resize(bucketCount, -1);
                    for (SizeType item = 0; item < results.Count(); ++item)
                    {
                        const SizeType target = static_cast<SizeType>(
                            HashRows(results[item].SelectedRows)) & (bucketCount - 1);
                        nexts[item] = heads[target];
                        heads[target] = static_cast<Int32>(item);
                    }
                }
            }

            return results;
        }

        /// <summary>统计解的个数，不保留解的内容。</summary>
        /// <param name="limit">最多统计多少个解；小于等于 0 表示不设上限。</param>
        /// <returns>解的个数；达到上限时返回 limit（即「至少有 limit 个」）。</returns>
        /// <remarks>
        /// 只计数不存储，因此解数很大的实例（8 皇后 92 个、13 皇后 73712 个）
        /// 不会产生与解数成正比的内存开销。被节点上限打断时返回已统计到的个数，
        /// 此时结果偏小，是否完整请用 WasAborted() 判断。
        /// </remarks>
        [[nodiscard]] Int64 CountSolutions(Int64 limit)
        {
            const Int64 effective = (limit <= 0) ? kUnlimitedSolutions : limit;
            RunSearch(effective, false);
            return foundCount_;
        }

        /// <summary>设置后续搜索允许摘除的节点数上限。</summary>
        /// <param name="limit">节点上限；小于等于 0 表示不设上限。</param>
        /// <remarks>
        /// 上限在每次进入搜索递归时检查，超过后立即置 Aborted 并逐层回退，不会
        /// 把结构留在半覆盖状态。计数器在每次 Solve / SolveBest / Enumerate /
        /// CountSolutions 开始时清零，所以上限是「一次求解」的预算，可用来给
        /// 不可预期的实例加保险丝。
        /// </remarks>
        void SetNodeLimit(Int64 limit) noexcept
        {
            nodeLimit_ = limit;
        }

        /// <summary>取最近一次搜索的累计节点代价。</summary>
        /// <returns>上一次搜索摘除过的节点总数（与结果里的 NodesExplored 同源）；尚未搜索时为 0。</returns>
        [[nodiscard]] Int64 NodeCount() const noexcept
        {
            return nodesExplored_;
        }

        /// <summary>列数（主列 + 次级列）。</summary>
        /// <returns>当前已声明的列总数。</returns>
        [[nodiscard]] Int32 ColumnCount() const noexcept
        {
            return columnTotal_;
        }

        /// <summary>行数。</summary>
        /// <returns>已被接受的 AddRow 次数；被拒绝的行不计入。</returns>
        [[nodiscard]] Int32 RowCount() const noexcept
        {
            return rowCount_;
        }

        /// <summary>主列个数。</summary>
        /// <returns>构造时传入的列数；次级列不计入。</returns>
        [[nodiscard]] Int32 PrimaryColumnCount() const noexcept
        {
            return primaryCount_;
        }

        /// <summary>最近一次搜索是否因节点上限被打断。</summary>
        /// <returns>被打断过返回 true；正常结束（无论有无解）返回 false。</returns>
        [[nodiscard]] bool WasAborted() const noexcept
        {
            return aborted_;
        }

        /// <summary>最近一次搜索进入了多少次递归（搜索树结点数）。</summary>
        /// <returns>累计步数；用它和 NodeCount() 可以粗估不同建模方式的开销。</returns>
        [[nodiscard]] Int64 SearchStepCount() const noexcept
        {
            return searchSteps_;
        }

        /// <summary>只读访问节点 arena，用于调试与内存占用统计。</summary>
        /// <returns>全部 DLX 节点的常量引用；下标即节点句柄。</returns>
        [[nodiscard]] const Collections::List<DlxNode>& Nodes() const noexcept
        {
            return nodes_;
        }

    private:
        /// <summary>「不设上限」使用的哨兵值。</summary>
        static constexpr Int64 kUnlimitedSolutions = 0x7FFFFFFFFFFFFFFFLL;

        /// <summary>按 arena 下标取节点（可写）。</summary>
        /// <param name="index">节点下标，调用方须保证在 [0, 节点数) 内。</param>
        /// <returns>该节点的引用；arena 扩容会使引用失效。</returns>
        [[nodiscard]] DlxNode& NodeAt(Int32 index) noexcept
        {
            return nodes_[static_cast<SizeType>(index)];
        }

        /// <summary>按 arena 下标取节点（只读）。</summary>
        /// <param name="index">节点下标，调用方须保证在 [0, 节点数) 内。</param>
        /// <returns>该节点的常量引用。</returns>
        [[nodiscard]] const DlxNode& NodeAt(Int32 index) const noexcept
        {
            return nodes_[static_cast<SizeType>(index)];
        }

        /// <summary>把一个列头节点追加到水平环尾部（根节点之前）。</summary>
        /// <param name="secondary">true 表示这是一个次级列。</param>
        /// <returns>新列头节点的下标，等于追加前的节点数。</returns>
        /// <remarks>
        /// 列头在垂直环上只指向自己，被选中的行节点随后插到它前面。追加顺序
        /// 保证「主列在前、次级列在后」，搜索时的列扫描依赖这一点。
        /// </remarks>
        Int32 AppendColumnHeader(bool secondary)
        {
            const Int32 header = static_cast<Int32>(nodes_.Count());
            const Int32 lastColumn = NodeAt(0).Left;

            DlxNode node{};
            node.Left = lastColumn;
            node.Right = 0;
            node.Up = header;
            node.Down = header;
            node.Column = header;
            node.Row = -1;
            node.Size = 0;
            node.Secondary = secondary ? 1 : 0;
            nodes_.Add(node);

            NodeAt(lastColumn).Right = header;
            NodeAt(0).Left = header;
            ++columnTotal_;
            return header;
        }
        /// <param name="required">需要的最小节点容量。</param>
        /// <remarks>
        /// 容量已足够时立刻返回；扩容后旧下标依然有效，只有引用会失效。
        /// 增长上界取 2^31-1（arena 下标是 Int32），因此循环不会溢出。
        /// </remarks>
        void EnsureArena(SizeType required)
        {
            if (required <= nodes_.Capacity())
            {
                return;
            }

            constexpr SizeType limit = static_cast<SizeType>(0x7FFFFFFF);
            if (required > limit)
            {
                required = limit;
            }

            SizeType capacity = (nodes_.Capacity() == 0) ? 64 : nodes_.Capacity();
            while (capacity < required)
            {
                // 先判断再翻倍，避免 capacity * 2 越过 SizeType 的可用范围。
                if (capacity > limit / 2)
                {
                    capacity = limit;
                    break;
                }
                capacity *= 2;
            }
            nodes_.Reserve(capacity);
        }

        /// <summary>推进「行内重复列」检测的时间戳（溢出时整体清零后重来）。</summary>
        /// <remarks>用时间戳代替每次 AddRow 都清零标记数组，使校验保持 O(行长)。</remarks>
        void BeginMarkEpoch() noexcept
        {
            if (markEpoch_ == 0x7FFFFFFF)
            {
                for (SizeType index = 0; index < marks_.Count(); ++index)
                {
                    marks_[index] = 0;
                }
                markEpoch_ = 1;
                return;
            }
            ++markEpoch_;
        }

        /// <summary>把一列从水平环上摘下，并摘除该列所涉各行在其余列上的节点。</summary>
        /// <param name="header">列头节点下标。</param>
        /// <remarks>
        /// 这是 DLX 的 cover：先断开列头与左右邻居（该列不再被搜索看到），再沿
        /// 垂直环遍历每一行，把行里其余节点从各自列的垂直环上摘下。摘除只改
        /// 邻居的 Up / Down，不改节点自己的 Up / Down，因此 UncoverColumn 能沿
        /// 反方向原样挂回。顺带维护列大小（S 启发就靠它）。
        /// </remarks>
        void CoverColumn(Int32 header)
        {
            const Int32 headerLeft = NodeAt(header).Left;
            const Int32 headerRight = NodeAt(header).Right;
            NodeAt(headerLeft).Right = headerRight;
            NodeAt(headerRight).Left = headerLeft;
            ++nodesExplored_;

            for (Int32 row = NodeAt(header).Down; row != header; row = NodeAt(row).Down)
            {
                for (Int32 node = NodeAt(row).Right; node != row; node = NodeAt(node).Right)
                {
                    const Int32 up = NodeAt(node).Up;
                    const Int32 down = NodeAt(node).Down;
                    NodeAt(up).Down = down;
                    NodeAt(down).Up = up;
                    --NodeAt(NodeAt(node).Column).Size;
                    ++nodesExplored_;
                }
            }
        }

        /// <summary>CoverColumn 的逆操作：按相反顺序把列与节点挂回环上。</summary>
        /// <param name="header">列头节点下标。</param>
        /// <remarks>
        /// 遍历方向必须与 cover 相反（行从 Up 方向、行内节点从 Left 方向），否则
        /// 邻居关系会被挂到错误的位置，后续搜索会遍历到失效节点。
        /// </remarks>
        void UncoverColumn(Int32 header)
        {
            for (Int32 row = NodeAt(header).Up; row != header; row = NodeAt(row).Up)
            {
                for (Int32 node = NodeAt(row).Left; node != row; node = NodeAt(node).Left)
                {
                    const Int32 column = NodeAt(node).Column;
                    const Int32 up = NodeAt(node).Up;
                    const Int32 down = NodeAt(node).Down;
                    NodeAt(down).Up = node;
                    NodeAt(up).Down = node;
                    ++NodeAt(column).Size;
                }
            }

            const Int32 headerLeft = NodeAt(header).Left;
            const Int32 headerRight = NodeAt(header).Right;
            NodeAt(headerLeft).Right = header;
            NodeAt(headerRight).Left = header;
        }

        /// <summary>节点上限是否已被突破。</summary>
        /// <returns>设置过上限且当前代价已超过它时返回 true。</returns>
        [[nodiscard]] bool IsNodeLimitReached() const noexcept
        {
            return nodeLimit_ > 0 && nodesExplored_ > nodeLimit_;
        }

        /// <summary>把当前搜索路径记为一个解（或只增加计数）。</summary>
        /// <remarks>
        /// 行号先排序再写入结果，满足「SelectedRows 按输入顺序」的约定；只计数
        /// 模式下不构造结果对象，避免大解数实例的内存开销。
        /// </remarks>
        void RecordSolution()
        {
            ++foundCount_;
            if (!retainSolutions_)
            {
                return;
            }

            ExactCoverResult result;
            result.Solved = true;
            result.NodesExplored = nodesExplored_;
            result.SearchSteps = searchSteps_;
            result.SelectedRows.Reserve(partialRows_.Count());
            for (SizeType index = 0; index < partialRows_.Count(); ++index)
            {
                result.SelectedRows.Add(partialRows_[index]);
            }
            result.SelectedRows.Sort();
            solutions_.Add(std::move(result));
        }

        /// <summary>Algorithm X 的递归主体。</summary>
        /// <returns>true 表示「已收集够解，整个搜索应立即停止」。</returns>
        /// <remarks>
        /// 每层都保证：无论返回 true 还是 false，进入本层时被 cover 的列都已
        /// uncover 回来，结构恢复到本层入口状态。这条不变量是对象能反复求解、
        /// 以及在节点上限处干净退出的前提。
        /// </remarks>
        bool Search()
        {
            ++searchSteps_;

            if (IsNodeLimitReached())
            {
                aborted_ = true;
                return true;
            }

            const Int32 firstColumn = NodeAt(0).Right;

            // 根节点后面已经没有主列（次级列一定排在其后）→ 所有主列都被覆盖。
            if (firstColumn == 0 || NodeAt(firstColumn).Secondary != 0)
            {
                RecordSolution();
                return foundCount_ >= solutionLimit_;
            }

            // S 启发：挑 1 的个数最少的列；平局取列号最小者（严格小于比较）。
            Int32 chosen = firstColumn;
            Int32 bestSize = NodeAt(chosen).Size;
            for (Int32 column = NodeAt(firstColumn).Right;
                 column != 0 && NodeAt(column).Secondary == 0;
                 column = NodeAt(column).Right)
            {
                const Int32 size = NodeAt(column).Size;
                if (size < bestSize)
                {
                    bestSize = size;
                    chosen = column;
                }
            }

            // 该列一行可选也没有 → 死列，直接剪枝，不必进入任何一行的尝试。
            if (bestSize == 0)
            {
                return false;
            }

            CoverColumn(chosen);

            bool stop = false;
            Int32 row = NodeAt(chosen).Down;
            while (row != chosen)
            {
                partialRows_.Add(NodeAt(row).Row);

                Int32 node = NodeAt(row).Right;
                while (node != row)
                {
                    CoverColumn(NodeAt(node).Column);
                    node = NodeAt(node).Right;
                }

                stop = Search();

                node = NodeAt(row).Left;
                while (node != row)
                {
                    UncoverColumn(NodeAt(node).Column);
                    node = NodeAt(node).Left;
                }
                partialRows_.PopBack();

                if (stop)
                {
                    break;
                }
                row = NodeAt(row).Down;
            }

            UncoverColumn(chosen);
            return stop;
        }

        /// <summary>复位搜索状态后跑一次完整搜索。</summary>
        /// <param name="solutionLimit">累计找到多少个解后停止，必须为正。</param>
        /// <param name="retain">true 表示保留解的完整内容，false 只计数。</param>
        void RunSearch(Int64 solutionLimit, bool retain)
        {
            partialRows_.Clear();
            solutions_.Clear();
            foundCount_ = 0;
            nodesExplored_ = 0;
            searchSteps_ = 0;
            aborted_ = false;
            retainSolutions_ = retain;
            solutionLimit_ = (solutionLimit < 1) ? 1 : solutionLimit;

            (void)Search();

            partialRows_.Clear();
        }

        /// <summary>把已找到的第 index 个解（或中止标志）打包成返回值。</summary>
        /// <param name="index">解下标；不小于 solutions_.Count() 时返回失败结果。</param>
        /// <returns>填充好代价字段的结果；Aborted 与 Solved 按本次搜索状态填写。</returns>
        [[nodiscard]] ExactCoverResult BuildResult(SizeType index) const
        {
            ExactCoverResult result;
            result.NodesExplored = nodesExplored_;
            result.SearchSteps = searchSteps_;

            if (aborted_)
            {
                result.Aborted = true;
                result.Solved = false;
                return result;
            }

            if (index < solutions_.Count())
            {
                result.Solved = solutions_[index].Solved;
                result.SelectedRows.AddRange(solutions_[index].SelectedRows);
            }
            return result;
        }

        /// <summary>计算行集合的哈希值（FNV-1a，输入须已升序）。</summary>
        /// <param name="rows">行号列表。</param>
        /// <returns>64 位哈希，仅用于去重表的桶选择。</returns>
        [[nodiscard]] static UInt64 HashRows(const Collections::List<Int32>& rows) noexcept
        {
            UInt64 hash = 1469598103934665603ULL;
            for (SizeType index = 0; index < rows.Count(); ++index)
            {
                UInt32 value = static_cast<UInt32>(rows[index]);
                for (Int32 byte = 0; byte < 4; ++byte)
                {
                    hash ^= static_cast<UInt64>(value & 0xFFu);
                    hash *= 1099511628211ULL;
                    value >>= 8;
                }
            }
            return hash;
        }

        /// <summary>判断两个已升序的行集合是否完全相同。</summary>
        /// <param name="left">左侧行集合。</param>
        /// <param name="right">右侧行集合。</param>
        /// <returns>长度与逐项元素都相同时返回 true。</returns>
        [[nodiscard]] static bool SameRows(const Collections::List<Int32>& left,
                                          const Collections::List<Int32>& right) noexcept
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

        /// <summary>节点 arena：下标即节点句柄，容量只增不减。</summary>
        Collections::List<DlxNode> nodes_;
        /// <summary>AddRow 里检测行内重复列用的时间戳数组，长度等于列数。</summary>
        Collections::List<Int32> marks_;
        /// <summary>重复列检测的当前时间戳。</summary>
        Int32 markEpoch_ = 0;
        /// <summary>主列个数（构造时传入）。</summary>
        Int32 primaryCount_ = 0;
        /// <summary>列总数（主列 + 次级列）。</summary>
        Int32 columnTotal_ = 0;
        /// <summary>已接受的行数。</summary>
        Int32 rowCount_ = 0;
        /// <summary>一次搜索的节点上限；小于等于 0 表示不限制。</summary>
        Int64 nodeLimit_ = 0;
        /// <summary>本次搜索摘除的节点数。</summary>
        Int64 nodesExplored_ = 0;
        /// <summary>本次搜索进入递归的次数。</summary>
        Int64 searchSteps_ = 0;
        /// <summary>本次搜索找到的解个数（只计数模式下同样有效）。</summary>
        Int64 foundCount_ = 0;
        /// <summary>本次搜索最多返回多少个解。</summary>
        Int64 solutionLimit_ = 1;
        /// <summary>是否因节点上限被打断。</summary>
        bool aborted_ = false;
        /// <summary>是否保留解的完整内容（false 表示只计数）。</summary>
        bool retainSolutions_ = false;
        /// <summary>当前搜索路径上已选中的行号。</summary>
        Collections::List<Int32> partialRows_;
        /// <summary>本次搜索找到的解（retainSolutions_ 为 true 时填充）。</summary>
        Collections::List<ExactCoverResult> solutions_;
    };

    /// <summary>
    /// 数独求解器：把 9×9 数独建模成 324 主列 / 729 行的精确覆盖问题后交给 DLX。
    /// </summary>
    /// <remarks>
    /// 建模方式（Donald Knuth 提出的经典四约束编码）：
    ///   * 格约束 CellColumn = r*9+c：每个格子恰好填一个数；
    ///   * 行数约束 RowDigitColumn = 81 + r*9+d：第 r 行恰好出现一次数字 d；
    ///   * 列数约束 ColDigitColumn = 162 + c*9+d：第 c 列恰好出现一次数字 d；
    ///   * 宫约束 BoxDigitColumn = 243 + b*9+d：第 b 宫恰好出现一次数字 d。
    /// 每个候选「在第 r 行第 c 列填 d」对应一行，覆盖上述四列；四组约束都是
    /// 主列，所以一个解天然等价于一张合法且填满的数独盘面。
    ///
    /// 给定线索的处理：只保留与线索一致的候选行（线索格只留一个候选），因此
    /// 线索冲突（同行同数、同宫同数等）会直接表现为无解，不需要额外校验。
    /// 所有函数都不抛异常，非法输入返回 false / 0。
    /// </remarks>
    class SudokuSolver final
    {
    public:
        /// <summary>盘面边长（9）。</summary>
        static constexpr Int32 Size = 9;

        /// <summary>盘面格子总数（81），也是 <c>Solve</c> 要求的输入长度。</summary>
        static constexpr Int32 CellCount = 81;

        /// <summary>精确覆盖问题的列数（4 组约束 × 81 个格 / 行 / 列 / 宫 = 324）。</summary>
        static constexpr Int32 ConstraintCount = 324;

        /// <summary>候选行总数（81 格 × 9 个数字 = 729）。</summary>
        static constexpr Int32 PatternCount = 729;

        /// <summary>求解一个 9×9 数独，成功时把答案写回 <paramref name="grid"/>。</summary>
        /// <param name="grid">
        /// 长度必须为 81 的盘面，行主序；0 表示空格，1..9 表示给定线索。
        /// </param>
        /// <returns>求得解时返回 true 并把 81 个数写回 grid；无解或输入非法返回 false。</returns>
        /// <remarks>
        /// 输入非法（长度不是 81、线索值不在 0..9）时立刻返回 false，grid 保持
        /// 不变。无解时同样返回 false 且不修改 grid，调用方可以把原盘面留作诊断。
        /// 多解盘面返回其中任意一个解，具体哪一个由 ExactCover 的确定性顺序决定。
        /// </remarks>
        [[nodiscard]] static bool Solve(Collections::List<Int32>& grid)
        {
            if (!IsValidGrid(grid))
            {
                return false;
            }

            ExactCover problem(ConstraintCount);
            Collections::List<Int32> patterns;
            if (!BuildProblem(grid, problem, patterns))
            {
                return false;
            }

            const ExactCoverResult result = problem.Solve();
            if (!result.Solved)
            {
                return false;
            }

            Collections::List<Int32> filled;
            filled.Resize(static_cast<SizeType>(CellCount), 0);
            for (SizeType index = 0; index < result.SelectedRows.Count(); ++index)
            {
                const Int32 pattern = patterns[static_cast<SizeType>(result.SelectedRows[index])];
                const Int32 digit = pattern % 10;
                const Int32 cell = pattern / 10;
                filled[static_cast<SizeType>(cell)] = digit;
            }

            for (SizeType index = 0; index < static_cast<SizeType>(CellCount); ++index)
            {
                if (filled[index] == 0)
                {
                    // 理论上不可能：324 个主列被覆盖即意味着 81 格全部填满。
                    return false;
                }
            }

            for (SizeType index = 0; index < static_cast<SizeType>(CellCount); ++index)
            {
                grid[index] = filled[index];
            }
            return true;
        }

        /// <summary>统计盘面的解的个数，最多数到 <paramref name="limit"/> 个。</summary>
        /// <param name="grid">长度必须为 81 的盘面，0 表示空格，1..9 表示线索。</param>
        /// <param name="limit">最多统计多少个解；小于 1 时按 1 处理（只判断「有没有解」）。</param>
        /// <returns>解的个数；达到上限时返回 limit，输入非法或无解时返回 0。</returns>
        /// <remarks>
        /// 只计数不保留解，所以即使盘面极其松散（例如全空盘面）也能通过 limit
        /// 把开销封住。判断唯一性请传 limit = 2：返回 1 表示唯一解，返回 2 表示
        /// 至少有两个解。
        /// </remarks>
        [[nodiscard]] static Int32 CountSolutions(const Collections::List<Int32>& grid, Int32 limit)
        {
            if (!IsValidGrid(grid))
            {
                return 0;
            }

            ExactCover problem(ConstraintCount);
            Collections::List<Int32> patterns;
            if (!BuildProblem(grid, problem, patterns))
            {
                return 0;
            }

            const Int64 cap = (limit < 1) ? 1 : static_cast<Int64>(limit);
            const Int64 found = problem.CountSolutions(cap);
            return static_cast<Int32>(found);
        }

    private:
        /// <summary>校验盘面长度与取值范围。</summary>
        /// <param name="grid">待校验的盘面。</param>
        /// <returns>长度为 81 且每个元素都落在 0..9 时返回 true。</returns>
        [[nodiscard]] static bool IsValidGrid(const Collections::List<Int32>& grid) noexcept
        {
            if (grid.Count() != static_cast<SizeType>(CellCount))
            {
                return false;
            }
            for (SizeType index = 0; index < grid.Count(); ++index)
            {
                if (grid[index] < 0 || grid[index] > Size)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>返回「第 row 行第 col 列所在的宫号」。</summary>
        /// <param name="row">行下标 0..8。</param>
        /// <param name="col">列下标 0..8。</param>
        /// <returns>宫号 0..8，按行优先编号。</returns>
        [[nodiscard]] static Int32 BoxOf(Int32 row, Int32 col) noexcept
        {
            return (row / 3) * 3 + (col / 3);
        }

        /// <summary>按盘面生成精确覆盖矩阵。</summary>
        /// <param name="grid">已校验过的盘面，0 表示空格。</param>
        /// <param name="problem">目标实例，列数必须已经是 ConstraintCount。</param>
        /// <param name="patterns">
        /// 输出参数：patterns[行号] = cell*10 + digit，用于把解解码回盘面。
        /// </param>
        /// <returns>矩阵构造成功返回 true；AddRow 被拒绝（节点超限）时返回 false。</returns>
        [[nodiscard]] static bool BuildProblem(const Collections::List<Int32>& grid,
                                               ExactCover& problem,
                                               Collections::List<Int32>& patterns)
        {
            patterns.Clear();
            patterns.Reserve(static_cast<SizeType>(PatternCount));

            for (Int32 row = 0; row < Size; ++row)
            {
                for (Int32 col = 0; col < Size; ++col)
                {
                    const Int32 cell = row * Size + col;
                    const Int32 given = grid[static_cast<SizeType>(cell)];
                    const Int32 from = (given == 0) ? 1 : given;
                    const Int32 to = (given == 0) ? Size : given;
                    const Int32 box = BoxOf(row, col);

                    for (Int32 digit = from; digit <= to; ++digit)
                    {
                        const Int32 zeroBased = digit - 1;
                        Collections::List<Int32> columns;
                        columns.Reserve(4);
                        columns.Add(cell);
                        columns.Add(81 + row * Size + zeroBased);
                        columns.Add(162 + col * Size + zeroBased);
                        columns.Add(243 + box * Size + zeroBased);

                        if (problem.AddRow(columns) < 0)
                        {
                            return false;
                        }
                        patterns.Add(cell * 10 + digit);
                    }
                }
            }
            return true;
        }
    };

    /// <summary>
    /// N 皇后计数器：n×n 棋盘上摆放 n 个互不攻击的皇后的方案数。
    /// </summary>
    /// <remarks>
    /// 建模方式：**基于 ExactCover 的次级列**，不用直接回溯。理由是这样完全
    /// 复用 DLX 的 S 启发与 O(1) 覆盖 / 回退，不需要为每个 n 维护一套位掩码
    /// 状态机，也就不会出现「DLX 与专用回溯两份逻辑、两套 bug」：
    ///   * 主列 n 个（列号 0..n-1）：第 r 行必须恰好放一个皇后；
    ///   * 次级列 n 个（列号 n..2n-1）：第 c 列至多一个皇后；
    ///   * 次级列 2n-1 个（列号 2n..4n-2）：主对角 r+c 至多一个皇后；
    ///   * 次级列 2n-1 个（列号 4n-1..6n-3）：副对角 r-c+n-1 至多一个皇后。
    /// 每个候选落子 (r, c) 是一行，覆盖主列 r 与上述三个次级列。因为「每行
    /// 恰好一个」已经由主列保证，解的数量就是互不攻击的摆法数量，与 A000170
    /// 序列一致。次级列从不被主动选中，只在落子时被摘除，这正是「至多一次」
    /// 语义。
    /// </remarks>
    class NQueens final
    {
    public:
        /// <summary>统计 n×n 棋盘的解数（OEIS A000170）。</summary>
        /// <param name="n">
        /// 棋盘边长，可建模范围是 [1, 23169]；小于 1 或超过上界时返回 0。
        /// </param>
        /// <returns>互不攻击的摆法数量；n 不可建模时返回 0。</returns>
        /// <remarks>
        /// 返回值用 Int64：n = 15 时解数已达 2279184，n = 27 时是
        /// 234907967154122528，都还在 Int64 范围内，但计算时间早已超出实用。
        /// 全部解都要枚举，耗时随 n 快速增长；只需判断「有没有解」的场景请改用
        /// FindOne。
        ///
        /// 上界 23169 来自 arena 的下标类型：模型有 4·n² 个行节点加 6n-1 个列头，
        /// 必须全部落在 Int32 内，即 4·n² + 6n - 1 ≤ 2³¹-1；n = 23169 时约 2.15e9，
        /// 已经是极限。这个规模的内存需求（约 32 字节/节点）远超实际机器，所以
        /// 真实可用范围由内存而非这个常量决定；超过上界时按「不可建模」返回 0，
        /// 而不是给出错误的计数。
        /// </remarks>
        [[nodiscard]] static Int64 CountSolutions(Int32 n)
        {
            if (!IsSupportedSize(n))
            {
                return 0;
            }

            ExactCover problem(n);
            if (!BuildProblem(n, problem))
            {
                return 0;
            }
            return problem.CountSolutions(0);
        }

        /// <summary>求一个 n 皇后的摆放方案。</summary>
        /// <param name="n">棋盘边长，可建模范围是 [1, 23169]。</param>
        /// <param name="columns">
        /// 输出参数：columns[行] = 该行皇后所在的列号（0 基）。成功时被调整为长度 n；
        /// 失败时内容保持不变。
        /// </param>
        /// <returns>找到方案返回 true；n 不可建模（小于 1 或超过 23169）或无解时返回 false。</returns>
        /// <remarks>
        /// n = 2 与 n = 3 无解（返回 false），n = 1 有唯一解。解的形态由 ExactCover
        /// 的确定性顺序决定，同一 n 每次调用都给出同一摆法。可建模上界的来历见
        /// CountSolutions 的说明。
        /// </remarks>
        [[nodiscard]] static bool FindOne(Int32 n, Collections::List<Int32>& columns)
        {
            if (!IsSupportedSize(n))
            {
                return false;
            }

            ExactCover problem(n);
            if (!BuildProblem(n, problem))
            {
                return false;
            }

            const ExactCoverResult result = problem.Solve();
            if (!result.Solved)
            {
                return false;
            }

            columns.Clear();
            columns.Resize(static_cast<SizeType>(n), 0);
            for (SizeType index = 0; index < result.SelectedRows.Count(); ++index)
            {
                const Int32 placement = result.SelectedRows[index];
                columns[static_cast<SizeType>(placement / n)] = placement % n;
            }
            return true;
        }

    private:
        /// <summary>可建模的最大棋盘边长：模型节点数必须落在 Int32 内。</summary>
        /// <remarks>
        /// 行节点 4·n² 个、列头 6n-1 个，要求 4·n² + 6n - 1 &lt;= 2³¹-1。
        /// 解这个不等式得 n &lt;= 23169；超过时 arena 下标会溢出，所以按不支持处理。
        /// </remarks>
        static constexpr Int32 MaxSupportedSize = 23169;

        /// <summary>判断棋盘边长是否落在可建模范围内。</summary>
        /// <param name="n">棋盘边长。</param>
        /// <returns>n 在 [1, MaxSupportedSize] 内时返回 true。</returns>
        [[nodiscard]] static constexpr bool IsSupportedSize(Int32 n) noexcept
        {
            return n >= 1 && n <= MaxSupportedSize;
        }

        /// <summary>按文档说明的四组约束把 n×n 棋盘编码成精确覆盖矩阵。</summary>
        /// <param name="n">棋盘边长，调用方须已用 IsSupportedSize 校验。</param>
        /// <param name="problem">已经用 n 个主列构造好的实例。</param>
        /// <returns>全部列头与 n*n 行都添加成功时返回 true。</returns>
        [[nodiscard]] static bool BuildProblem(Int32 n, ExactCover& problem)
        {
            const Int32 columnBase = n;
            const Int32 diagonalBase = columnBase + n;
            const Int32 antiBase = diagonalBase + (2 * n - 1);

            // 次级列共 5n-2 个：n 条列 + (2n-1) 条主对角 + (2n-1) 条副对角。
            const Int32 secondaryCount = 5 * n - 2;
            for (Int32 index = 0; index < secondaryCount; ++index)
            {
                problem.AddSecondaryColumn();
            }
            for (Int32 row = 0; row < n; ++row)
            {
                for (Int32 col = 0; col < n; ++col)
                {
                    Collections::List<Int32> cells;
                    cells.Reserve(4);
                    cells.Add(row);
                    cells.Add(columnBase + col);
                    cells.Add(diagonalBase + (row + col));
                    cells.Add(antiBase + (row - col + n - 1));
                    if (problem.AddRow(cells) < 0)
                    {
                        return false;
                    }
                }
            }
            return true;
        }
    };
}
