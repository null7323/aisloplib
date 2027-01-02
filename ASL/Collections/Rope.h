#pragma once

// ============================================================================
//  ASL/Collections/Rope.h
//  Rope —— 以平衡二叉字符串树表示大文本
//
//  为什么需要 Rope
//  --------------------------------------------------------------------------
//  连续缓冲（String / StringBuilder / List<char>）在末尾追加是最优的，但
//  **中间插入/删除**必须搬移后半段：在 10 MB 文档第 5 MB 处插一个字符要搬
//  5 MB。编辑器、日志查看器、增量解析器恰恰是"任意位置小改动"的负载。
//
//  Boehm、Atkinson、Plass 在 1995 年的 *Ropes: an Alternative to Strings*
//  中把字符串表示成一棵叶子存文本片段、内部结点存左右子树的树：
//    * 拼接（concatenate）只需新建一个根，O(1)（若随后做平衡，O(log n)）；
//    * 按位置切割（split）沿一条根到叶的路径下降，O(log n)（论文原型）；
//    * 插入 = split + concat，删除 = 两次 split + concat，均 O(log n)。
//  本实现为了在"切掉一大段"后仍严格保持 AVL，在 split 的每一层用 join
//  重组剩余部分，因此 split 最坏 O(log^2 n)；树高仍是 O(log n)，且该常数
//  很小（1 MB 文本树高约 11 层），实际代价远低于连续缓冲的 O(n) 搬移。
//    * 叶子上限把"局部修改"限制在常数大小的缓冲区里，不会为了改 1 个字符
//      而触碰整篇文档。
//  这正是本实现采用的结构。与原论文的差别：本实现**不做不可变共享（COW）**，
//  拷贝就是深拷贝（见下方"拷贝语义"），换取实现与生命周期管理上的简单。
//
//  平衡策略
//  --------------------------------------------------------------------------
//  使用 AVL 高度平衡，而不是按字符数做重量平衡（BB[α]）。两者都能给出
//  O(log n) 树高；AVL 的 join/split 判据只看子树高度，旋转条件稳定，且
//  高度可以直接缓存在结点里供 Height() 断言使用。每个结点同时缓存
//  weight = **左子树字符总数**，这是按逻辑下标下降（At/Split）的依据；
//  weight 与 height 都在 UpdateNode 里由两个孩子重新计算，二者不会失配。
//
//  叶子与阈值
//  --------------------------------------------------------------------------
//  * 叶子存 ASL::String（不是 std::string）。理由：本库的 String 自带
//    内联缓冲（短叶零堆分配），并且与 StringView / ToString / SubString
//    的字符类型和内存约定完全一致，避免在两种字符串类型之间来回转换。
//  * 叶子最大 1024 个字符：一个叶子的追加、切分、局部拷贝都被限制在
//    1 KB 量级，能落在 L1 里；太小会让结点数与树高膨胀，太大又会让叶内
//    插入退化成搬移。Boehm 等人的实现同样把叶子控制在数百到数千字节。
//  * Append/Prepend 优先把短文本并进边界叶子（合并后不超过 1024），
//    避免逐字符追加产生大量仅含 1 个字符的叶子碎片。
//  * 一次传入超过 1024 字符的文本时，BuildTree 在**建树阶段**递归二分，
//    直接生成大小均匀的一批叶子，而不是先做一串 join。
//
//  复杂度
//  --------------------------------------------------------------------------
//    Length/IsEmpty/Height/LeafCount(空树)   O(1)
//    At                                      O(log n)
//    Append/Prepend                          O(log n + 新增文本复制)，对短文本摊还 O(log n)
//    Insert/Erase/Replace                    O(log^2 n + 新增文本复制)
//    ToString                                O(n)
//    SubString                               O(log n + 结果长度)
//    IndexOf                                 O(n * m)（见方法注释）
//    Height                                  O(1)，实测由 AVL 保证 ≤ 1.44 log2(n+2)
//
//  拷贝语义
//  --------------------------------------------------------------------------
//  拷贝构造/拷贝赋值做**深拷贝**（递归复制整棵树）。为什么不共享（COW）：
//  COW 需要在每次修改时判断引用计数是否为 1、必要时沿路径复制结点，并且
//  要把引用计数藏进结点；对本库的使用场景（单个编辑器缓冲区、解析中间态）
//  带来的复杂度大于收益。代价是拷贝 O(n)，但语义与 List/String 一致，
//  不会出现"改副本动到原件"的意外。移动构造/移动赋值直接偷走根指针，
//  源对象回到合法的空 Rope 状态（Length()==0），noexcept。
//
//  异常约定（与 ASL 容器一致）
//  --------------------------------------------------------------------------
//  * At / Insert / Erase / Replace / SubString 的 position 超出
//    [0, Length()] 时抛 Runtime::ThrowHelpers::ThrowArgumentOutOfRange；
//  * Erase / Replace 的 count 超过"从 position 到末尾"的长度时**裁剪**，
//    不抛异常（与 GapBuffer::Delete 的约定一致，便于写"删到行尾"这类代码）；
//  * SubString 的 count 同样裁剪；SubString(0, 0) 返回空串；
//  * IndexOf 的 from 超过 Length() 时返回 -1，对齐 std::string::find 的
//    语义（find 在 pos > size() 时返回 npos），而不是抛异常。
//
//  为什么没有零拷贝 SubView
//  --------------------------------------------------------------------------
//  本实现允许在任意位置插入/删除，叶子的 String 可能被追加、被切分、被
//  销毁；对外暴露"指向叶子内部的视图"会在下一次修改后悬空。要安全地做
//  零拷贝视图，必须引入整棵树级别的生命周期句柄或引用计数（即走向 COW），
//  与本实现的取舍冲突。因此 SubString 返回拥有内存的 String；需要零拷贝
//  扫描时请在 Rope 上直接做遍历（IndexOf 内部就是先扁平化再比较）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Runtime/Exceptions.h"

#include <memory>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    // ------------------------------------------------------------------------
    //  Implementation —— Rope 的结点与树算法
    //
    //  单独放在 Implementation 命名空间，避免污染 ASL::Collections 的公开
    //  名字；这些符号是实现细节，不承诺 ABI/API 稳定。
    // ------------------------------------------------------------------------
    namespace Implementation
    {
        /// <summary>Rope 树结点：叶子存文本，内部结点存两个孩子与子树统计量。</summary>
        /// <remarks>
        /// 不变量：
        /// <list type="bullet">
        /// <item>叶子满足 <c>left == nullptr &amp;&amp; right == nullptr</c>，
        ///       且 <c>text.Length() ∈ [1, MaxLeafLength]</c>；</item>
        /// <item>内部结点 <c>left != nullptr &amp;&amp; right != nullptr</c>，
        ///       且 <c>text</c> 为空（文本只存在于叶子）；</item>
        /// <item><c>weight</c> 恒等于左子树的字符总数，<c>total</c> 恒等于
        ///       整棵子树的字符总数，<c>height</c> 为空树 0、叶子 1；</item>
        /// <item>任意结点左右子树高度差不超过 1（AVL）。</item>
        /// </list>
        /// 内部结点也保存一个空的 String：它只占内联缓冲，不会堆分配，换来
        /// 结点布局统一、析构路径统一，不需要为叶子/内部写两套释放逻辑。
        /// </remarks>
        struct RopeNode
        {
            /// <summary>叶子持有的文本；内部结点恒为空串。</summary>
            String text;

            /// <summary>左子树；叶子为空。</summary>
            std::unique_ptr<RopeNode> left;

            /// <summary>右子树；叶子为空。</summary>
            std::unique_ptr<RopeNode> right;

            /// <summary>左子树的字符总数（按逻辑下标下降时使用）。</summary>
            SizeType weight = 0;

            /// <summary>整棵子树的字符总数（Length / Split 的快速判据）。</summary>
            SizeType total = 0;

            /// <summary>子树高度：空树 0、叶子 1、内部结点 1 + max(左右)。</summary>
            SizeType height = 1;

            /// <summary>是否为叶子结点。</summary>
            /// <returns>没有孩子时为 true。</returns>
            [[nodiscard]] bool IsLeaf() const noexcept
            {
                return left == nullptr && right == nullptr;
            }
        };

        /// <summary>结点所有权指针：用 unique_ptr 表达"父结点独占孩子"。</summary>
        using RopeNodePtr = std::unique_ptr<RopeNode>;

        /// <summary>
        /// 单个叶子的最大字符数（也是 Append/Prepend 合并的上限）。
        /// </summary>
        /// <remarks>
        /// 1024 的选择见文件头：保证叶内操作落在 L1，同时让 10 万字符的文本
        /// 只有约 100 个叶子、树高约 7，不会让结点开销喧宾夺主。
        /// </remarks>
        inline constexpr SizeType MaxLeafLength = 1024;

        /// <summary>重新计算结点的 weight / total / height。</summary>
        /// <param name="node">待更新结点，必须非空。</param>
        /// <remarks>
        /// 三个统计量必须一起更新：只改 total 而忘了 weight，按位置下降就会
        /// 走错子树；只改 height 而忘了 total，Length() 会与真实字符数脱节。
        /// 所有会改变孩子的地方（旋转、join、split、叶内追加）都只通过这里
        /// 刷新，避免出现"某个分支漏更新"的隐蔽错误。
        /// </remarks>
        inline void UpdateNode(RopeNode* node) noexcept
        {
            const SizeType leftLength = node->left ? node->left->total : 0;
            const SizeType rightLength = node->right ? node->right->total : 0;
            const SizeType leftHeight = node->left ? node->left->height : 0;
            const SizeType rightHeight = node->right ? node->right->height : 0;

            node->weight = leftLength;
            node->total = leftLength + rightLength + node->text.Length();
            node->height = 1 + ((leftHeight > rightHeight) ? leftHeight : rightHeight);
        }

        /// <summary>创建一个叶子结点，内容从视图深拷贝。</summary>
        /// <param name="text">源文本，长度必须大于 0。</param>
        /// <returns>新叶子。</returns>
        inline RopeNodePtr MakeLeaf(StringView text)
        {
            auto node = std::make_unique<RopeNode>();
            node->text = String(text.Data(), text.Length());
            UpdateNode(node.get());
            return node;
        }

        /// <summary>用两个非空子树创建一个内部结点（不做平衡）。</summary>
        /// <param name="left">左子树，可为空。</param>
        /// <param name="right">右子树，可为空。</param>
        /// <returns>新根；任一参数为空时直接返回另一侧。</returns>
        /// <remarks>
        /// 这是 join 的"基础情形"。平衡由 JoinTrees 上的旋转负责，因此本函数
        /// 只保证统计量正确；直接把两个高度差 2 以上的树接起来会暂时破坏
        /// AVL 不变量，调用方必须在返回后立即 BalanceNode。
        /// </remarks>
        inline RopeNodePtr MakeBranch(RopeNodePtr left, RopeNodePtr right)
        {
            if (!left) { return right; }
            if (!right) { return left; }

            auto node = std::make_unique<RopeNode>();
            node->left = std::move(left);
            node->right = std::move(right);
            UpdateNode(node.get());
            return node;
        }

        /// <summary>左旋：右孩子上升为根，当前结点成为其左孩子。</summary>
        /// <param name="node">当前根，右孩子必须存在。</param>
        /// <returns>新的子树根。</returns>
        /// <remarks>
        /// 只在 BalanceNode 判定右子树比左子树高 2 以上时调用，因此 node 的
        /// 右孩子一定是内部结点（叶子高度为 1，不可能比另一侧高 2）。
        /// 旋转后两个受影响的结点都由 UpdateNode 重算统计量。
        /// </remarks>
        inline RopeNodePtr RotateLeft(RopeNodePtr node)
        {
            RopeNodePtr pivot = std::move(node->right);
            node->right = std::move(pivot->left);
            UpdateNode(node.get());
            pivot->left = std::move(node);
            UpdateNode(pivot.get());
            return pivot;
        }

        /// <summary>右旋：左孩子上升为根，当前结点成为其右孩子。</summary>
        /// <param name="node">当前根，左孩子必须存在。</param>
        /// <returns>新的子树根。</returns>
        inline RopeNodePtr RotateRight(RopeNodePtr node)
        {
            RopeNodePtr pivot = std::move(node->left);
            node->left = std::move(pivot->right);
            UpdateNode(node.get());
            pivot->right = std::move(node);
            UpdateNode(pivot.get());
            return pivot;
        }

        /// <summary>把刚被修改过的子树重新恢复为 AVL 平衡。</summary>
        /// <param name="node">子树根。</param>
        /// <returns>平衡后的子树根（可能换根）。</returns>
        /// <remarks>
        /// 只处理"高度差为 2"的情形：调用点（join/split）每次只让一侧高度
        /// 增加或减少 1，因此一次单旋或双旋足够；不必循环，也不会出现差 3。
        /// 双旋判据看孩子哪一侧更高，与教科书 AVL 完全一致。
        /// </remarks>
        inline RopeNodePtr BalanceNode(RopeNodePtr node)
        {
            if (!node || node->IsLeaf()) { return node; }

            const SizeType leftHeight = node->left->height;
            const SizeType rightHeight = node->right->height;

            if (leftHeight > rightHeight + 1)
            {
                RopeNode* leftChild = node->left.get();
                if (leftChild->left->height < leftChild->right->height)
                {
                    // LR：先把左孩子的右孩子转上来，再对根右旋。
                    node->left = RotateLeft(std::move(node->left));
                    UpdateNode(node.get());
                }
                return RotateRight(std::move(node));
            }

            if (rightHeight > leftHeight + 1)
            {
                RopeNode* rightChild = node->right.get();
                if (rightChild->right->height < rightChild->left->height)
                {
                    // RL：先把右孩子的左孩子转上来，再对根左旋。
                    node->right = RotateRight(std::move(node->right));
                    UpdateNode(node.get());
                }
                return RotateLeft(std::move(node));
            }

            return node;
        }

        /// <summary>拼接两棵树并保持 AVL 平衡。</summary>
        /// <param name="left">左树，可为空。</param>
        /// <param name="right">右树，可为空。</param>
        /// <returns>拼接后的子树根。</returns>
        /// <remarks>
        /// 标准 AVL join：沿较高的那棵树的外侧脊下降，把另一棵树接到第一个
        /// 高度足够接近的位置，回溯时逐层 BalanceNode。下降深度不超过两棵树
        /// 的高度差，因此 O(|h(left) - h(right)|) = O(log n)，而不是把较矮树
        /// 的每个结点重新插入。空树直接返回另一侧，保证 Append 到空 Rope
        /// 不需要额外的特殊路径。
        /// </remarks>
        inline RopeNodePtr JoinTrees(RopeNodePtr left, RopeNodePtr right)
        {
            if (!left) { return right; }
            if (!right) { return left; }

            if (left->height > right->height + 1)
            {
                left->right = JoinTrees(std::move(left->right), std::move(right));
                UpdateNode(left.get());
                return BalanceNode(std::move(left));
            }

            if (right->height > left->height + 1)
            {
                right->left = JoinTrees(std::move(left), std::move(right->left));
                UpdateNode(right.get());
                return BalanceNode(std::move(right));
            }

            return MakeBranch(std::move(left), std::move(right));
        }

        /// <summary>按逻辑下标把树切成 [0, index) 与 [index, total) 两棵。</summary>
        /// <param name="node">源子树，会被移入并拆解。</param>
        /// <param name="index">切点，允许 0 与 total。</param>
        /// <returns>左右两棵平衡子树；边界情形返回空指针。</returns>
        /// <remarks>
        /// 切点落在内部结点时，比较 weight（左子树长度）决定向哪边下降；
        /// 正好等于 weight 时直接把左右孩子拆开，一次比较就完成。
        /// 切点落在叶子内部时把 String 一分为二——这是唯一需要复制字符的
        /// 地方，复制量不超过 1024。
        ///
        /// 注意：切掉一整段后，剩余孩子的高度可能一次下降很多（例如切点紧贴
        /// 左子树开头，左子树几乎全部进入左结果），此时"改孩子 + 一次旋转"
        /// 无法恢复 AVL（一次旋转最多消掉 2 层高度差）。因此这里不在原结点
        /// 上就地修补，而是用 JoinTrees 把"切剩的部分"与另一侧兄弟重新拼接：
        /// join 自身沿高度脊下降并逐层平衡，能处理任意高度差。代价是 split
        /// 最坏 O(log^2 n)（路径每层一次 join），但树高仍为 O(log n)，且正确性
        /// 由 join 的 AVL 不变量直接保证。
        /// </remarks>
        inline std::pair<RopeNodePtr, RopeNodePtr> SplitTree(RopeNodePtr node, SizeType index)
        {
            if (!node) { return {nullptr, nullptr}; }
            if (index == 0) { return {nullptr, std::move(node)}; }
            if (index >= node->total) { return {std::move(node), nullptr}; }

            if (node->IsLeaf())
            {
                RopeNodePtr left = std::make_unique<RopeNode>();
                left->text = String(node->text.Data(), index);
                UpdateNode(left.get());

                RopeNodePtr right = std::make_unique<RopeNode>();
                right->text = String(node->text.Data() + index, node->text.Length() - index);
                UpdateNode(right.get());

                return {std::move(left), std::move(right)};
            }

            const SizeType leftLength = node->weight;

            if (index < leftLength)
            {
                auto parts = SplitTree(std::move(node->left), index);
                RopeNodePtr remainder =
                    JoinTrees(std::move(parts.second), std::move(node->right));
                return {std::move(parts.first), std::move(remainder)};
            }

            if (index > leftLength)
            {
                auto parts = SplitTree(std::move(node->right), index - leftLength);
                RopeNodePtr prefix =
                    JoinTrees(std::move(node->left), std::move(parts.first));
                return {std::move(prefix), std::move(parts.second)};
            }

            // 切点正好落在左右子树的分界：结点本身不再需要。
            RopeNodePtr left = std::move(node->left);
            RopeNodePtr right = std::move(node->right);
            return {std::move(left), std::move(right)};
        }

        /// <summary>递归二分地为一个字符串视图建树。</summary>
        /// <param name="data">字符起始地址。</param>
        /// <param name="length">字符数，必须大于 0。</param>
        /// <returns>平衡的子树根。</returns>
        /// <remarks>
        /// 每次在 length/2 处二分，深度为 ceil(log2(length / MaxLeafLength))，
        /// 生成的叶子大小在 [MaxLeafLength/2, MaxLeafLength] 之间。这比"逐叶
        /// join"少一层 O(log n) 的重复平衡，并且天然得到高度最小的树。
        /// 二分点可以落在任意字符之间：Rope 按字节索引，不假设 UTF-8 边界
        /// （与 String::Length 的字节语义一致）。
        /// </remarks>
        inline RopeNodePtr BuildTreeRange(const char* data, SizeType length)
        {
            if (length <= MaxLeafLength)
            {
                auto node = std::make_unique<RopeNode>();
                node->text = String(data, length);
                UpdateNode(node.get());
                return node;
            }

            const SizeType leftLength = length / 2;
            return MakeBranch(BuildTreeRange(data, leftLength),
                              BuildTreeRange(data + leftLength, length - leftLength));
        }

        /// <summary>把视图建成平衡 Rope 树；空视图返回空树。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>树根，空文本时为 nullptr。</returns>
        inline RopeNodePtr BuildTree(StringView text)
        {
            if (text.Length() == 0) { return nullptr; }
            return BuildTreeRange(text.Data(), text.Length());
        }

        /// <summary>深拷贝一棵子树。</summary>
        /// <param name="node">源子树，可为空。</param>
        /// <returns>独立的新树。</returns>
        /// <remarks>
        /// 递归深度等于树高 O(log n)，不会因文本很大而爆栈。这里不按字符
        /// 重新构建，而是逐结点复制：整棵树的形状、叶子边界、统计量都保持不变，
        /// 拷贝结果与原树在结构上完全同构，后续操作的复杂度不会因拷贝而变差。
        /// </remarks>
        inline RopeNodePtr CloneTree(const RopeNode* node)
        {
            if (!node) { return nullptr; }

            auto copy = std::make_unique<RopeNode>();
            copy->text = node->text;
            copy->weight = node->weight;
            copy->total = node->total;
            copy->height = node->height;
            copy->left = CloneTree(node->left.get());
            copy->right = CloneTree(node->right.get());
            return copy;
        }

        /// <summary>尝试把文本并进最右侧叶子。</summary>
        /// <param name="node">当前子树根，必须非空。</param>
        /// <param name="text">待追加文本。</param>
        /// <returns>合并成功返回 true；右边界叶子剩余空间不足返回 false。</returns>
        /// <remarks>
        /// 只沿 right 指针下降，因此是 O(log n)，且只在真正改动叶子时回溯
        /// 更新祖先的 total/weight/height。失败时不做任何修改，调用方可以
        /// 安全地退回"新建叶子 + join"的路径。这个优化直接对应文件头所说的
        /// "避免逐字符追加把树撑成一叶一字符"。
        /// </remarks>
        inline bool TryAppendToRightmostLeaf(RopeNode* node, StringView text)
        {
            if (node->IsLeaf())
            {
                if (node->text.Length() + text.Length() > MaxLeafLength) { return false; }
                node->text.Append(text.Data(), text.Length());
                UpdateNode(node);
                return true;
            }

            if (TryAppendToRightmostLeaf(node->right.get(), text))
            {
                UpdateNode(node);
                return true;
            }
            return false;
        }

        /// <summary>尝试把文本并进最左侧叶子（与 Append 对称）。</summary>
        /// <param name="node">当前子树根，必须非空。</param>
        /// <param name="text">待前插文本。</param>
        /// <returns>合并成功返回 true；左边界叶子空间不足返回 false。</returns>
        /// <remarks>
        /// 前插要在叶内头部插入。String 的可变接口只有 Append（返回新串的
        /// Insert 是纯函数，不修改自身），所以这里先在一次预留好的缓冲里拼出
        /// "text + 旧叶内容"，再整体移动回叶子。搬移量不超过 1024 个字符；
        /// 相比"新建单字符叶子再 join"，这点搬移便宜得多，而且避免了反复
        /// Prepend 造成叶子碎片化。
        /// </remarks>
        inline bool TryPrependToLeftmostLeaf(RopeNode* node, StringView text)
        {
            if (node->IsLeaf())
            {
                if (node->text.Length() + text.Length() > MaxLeafLength) { return false; }

                String merged;
                merged.Reserve(text.Length() + node->text.Length());
                merged.Append(text.Data(), text.Length());
                merged.Append(node->text.Data(), node->text.Length());
                node->text = std::move(merged);

                UpdateNode(node);
                return true;
            }

            if (TryPrependToLeftmostLeaf(node->left.get(), text))
            {
                UpdateNode(node);
                return true;
            }
            return false;
        }

        /// <summary>把子树中 [start, start + count) 的字符追加到输出串。</summary>
        /// <param name="node">当前子树，可为空。</param>
        /// <param name="start">相对当前子树的起始偏移。</param>
        /// <param name="count">要提取的字符数。</param>
        /// <param name="output">输出串。</param>
        /// <remarks>
        /// 与 SplitTree 不同，这里**不复制树**，只沿路径读取：跨过内部结点时
        /// 用 weight 把区间映射到左右孩子。递归深度 O(log n)，总工作量与结果
        /// 长度成正比，额外开销只有路径上的结点。
        /// </remarks>
        inline void CollectRange(const RopeNode* node, SizeType start, SizeType count, String& output)
        {
            if (!node || count == 0) { return; }

            if (node->IsLeaf())
            {
                output.Append(node->text.Data() + start, count);
                return;
            }

            const SizeType leftLength = node->weight;

            if (start < leftLength)
            {
                const SizeType available = leftLength - start;
                const SizeType take = (count < available) ? count : available;
                CollectRange(node->left.get(), start, take, output);
                count -= take;
                start = leftLength;
            }

            if (count > 0)
            {
                CollectRange(node->right.get(), start - leftLength, count, output);
            }
        }

        /// <summary>统计叶子数量（递归，深度 O(log n)）。</summary>
        /// <param name="node">子树，可为空。</param>
        /// <returns>叶子个数。</returns>
        /// <remarks>
        /// 不使用 vector 做显式栈，因为本函数标记为 noexcept：在 noexcept
        /// 函数里做可能抛 bad_alloc 的分配会直接 terminate。AVL 高度是对数级，
        /// 递归深度完全安全。
        /// </remarks>
        inline SizeType CountLeaves(const RopeNode* node) noexcept
        {
            if (!node) { return 0; }
            if (node->IsLeaf()) { return 1; }
            return CountLeaves(node->left.get()) + CountLeaves(node->right.get());
        }
    }  // namespace Implementation

    // ========================================================================
    //  Rope —— 平衡二叉字符串树
    // ========================================================================
    /// <summary>以 AVL 平衡的 rope 表示大文本，支持任意位置的高效插入与删除。</summary>
    /// <remarks>
    /// 本类是可变的（每次修改就地改变树），不是持久化数据结构；拷贝是深拷贝。
    /// 所有下标与长度都以 <c>Char</c>（即 <c>char</c>，UTF-8 字节）为单位，
    /// 与 ASL::String 的字节语义一致，不负责拆分码点。
    /// </remarks>
    class Rope final
    {
    public:
        /// <summary>字符类型；Rope 固定为 UTF-8 字节。</summary>
        using Char = char;

        /// <summary>长度 / 下标的无符号类型。</summary>
        using SizeType = ASL::SizeType;

        /// <summary>只读视图类型，便于与 String 互操作。</summary>
        using ViewType = ASL::StringView;

        // --------------------------------------------------------------------
        // 构造 / 析构 / 拷贝 / 移动
        // --------------------------------------------------------------------
        /// <summary>构造空 Rope（没有根结点，Length()==0，Height()==0）。</summary>
        Rope() noexcept = default;

        /// <summary>用一段文本构造；文本会被切分成不超过 1024 字符的叶子。</summary>
        /// <param name="text">初始文本，按值拷贝，不保留对调用方缓冲的引用。</param>
        explicit Rope(StringView text)
        {
            root = Implementation::BuildTree(text);
        }

        /// <summary>拷贝构造：深拷贝整棵树，副本与原件完全独立。</summary>
        /// <param name="other">源 Rope。</param>
        /// <remarks>
        /// 不共享结点，因此修改副本不会影响原件。代价是 O(n) 时间与 O(n)
        /// 额外内存；这是为了换取与 List/String 一致的普通值语义。
        /// </remarks>
        Rope(const Rope& other)
            : root(Implementation::CloneTree(other.root.get()))
        {
        }

        /// <summary>移动构造：偷走根指针，源对象变为合法的空 Rope。</summary>
        /// <param name="other">源 Rope。</param>
        Rope(Rope&& other) noexcept = default;

        /// <summary>拷贝赋值：先构造完整副本再替换，保证异常安全。</summary>
        /// <param name="other">源 Rope。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// 采用 copy-and-swap 的思路：如果克隆过程中抛异常，当前对象保持
        /// 原样；只有副本完整构造成功后才释放旧树。
        /// </remarks>
        Rope& operator=(const Rope& other)
        {
            if (this != &other)
            {
                Rope copy(other);
                root = std::move(copy.root);
            }
            return *this;
        }

        /// <summary>移动赋值：释放当前树并接管源树，源对象变空。</summary>
        /// <param name="other">源 Rope。</param>
        /// <returns>自身引用。</returns>
        Rope& operator=(Rope&& other) noexcept = default;

        /// <summary>析构：unique_ptr 链递归释放结点，深度为 O(log n)。</summary>
        ~Rope() = default;

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>字符总数（所有叶子 text.Length() 之和）。</summary>
        /// <returns>长度；空 Rope 为 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return root ? root->total : 0;
        }

        /// <summary>是否为空。</summary>
        /// <returns>没有字符时为 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return root == nullptr;
        }

        /// <summary>读取指定位置的字符。</summary>
        /// <param name="index">逻辑下标，从 0 开始。</param>
        /// <returns>该位置的字符。</returns>
        /// <exception cref="ArgumentOutOfRangeException">index 不小于 Length()。</exception>
        /// <remarks>
        /// 从根开始按 weight 下降：index &lt; weight 走左子树，否则减去 weight
        /// 走右子树。每一步排除一整棵子树，因此是 O(log n)，而不是 O(n)。
        /// </remarks>
        [[nodiscard]] Char At(SizeType index) const
        {
            if (!root || index >= root->total)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }

            const Implementation::RopeNode* node = root.get();
            while (!node->IsLeaf())
            {
                if (index < node->weight)
                {
                    node = node->left.get();
                }
                else
                {
                    index -= node->weight;
                    node = node->right.get();
                }
            }
            return node->text[index];
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>在末尾追加文本。</summary>
        /// <param name="text">待追加文本，按值拷贝。</param>
        /// <remarks>
        /// 快路径：右边界叶子合并后仍不超过 1024 字符时，直接追加到该叶子，
        /// 只回溯更新 O(log n) 个祖先的统计量；这避免了逐字符追加产生大量
        /// 单字符叶子。
        /// 慢路径：新建叶子（长文本则递归二分建树）后与当前树 join，仍为
        /// O(log n + 文本长度 / 叶容量)。整体对"多次追加"是摊还 O(log n)。
        /// </remarks>
        void Append(StringView text)
        {
            if (text.Length() == 0) { return; }

            if (!root)
            {
                root = Implementation::BuildTree(text);
                return;
            }

            if (Implementation::TryAppendToRightmostLeaf(root.get(), text))
            {
                return;
            }

            Implementation::RopeNodePtr addition = Implementation::BuildTree(text);
            root = Implementation::JoinTrees(std::move(root), std::move(addition));
        }

        /// <summary>在开头前插文本。</summary>
        /// <param name="text">待前插文本，按值拷贝。</param>
        /// <remarks>
        /// 与 Append 对称：优先并进最左侧叶子（叶内搬移不超过 1024 字符），
        /// 否则新建树后 join。这样反复 Prepend 不会退化成"一字符一叶"。
        /// </remarks>
        void Prepend(StringView text)
        {
            if (text.Length() == 0) { return; }

            if (!root)
            {
                root = Implementation::BuildTree(text);
                return;
            }

            if (Implementation::TryPrependToLeftmostLeaf(root.get(), text))
            {
                return;
            }

            Implementation::RopeNodePtr addition = Implementation::BuildTree(text);
            root = Implementation::JoinTrees(std::move(addition), std::move(root));
        }

        /// <summary>在指定位置插入文本。</summary>
        /// <param name="position">插入点，取值 [0, Length()]。</param>
        /// <param name="text">待插入文本，按值拷贝。</param>
        /// <exception cref="ArgumentOutOfRangeException">position 大于 Length()。</exception>
        /// <remarks>
        /// 插入 = 在 position 处 split，再依次 join：左 + 新文本 + 右。
        /// split 最坏 O(log^2 n)（每层用 join 重新平衡），两次 join 为
        /// O(log n)，因此总复杂度与文档总长度无关——这正是 rope 相对连续
        /// 缓冲的核心收益。
        /// 先构造中段再 split，是为了让分配失败时尽可能保留原树。
        /// </remarks>
        void Insert(SizeType position, StringView text)
        {
            const SizeType length = Length();
            if (position > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            if (text.Length() == 0) { return; }

            if (position == length)
            {
                Append(text);
                return;
            }
            if (position == 0)
            {
                Prepend(text);
                return;
            }

            Implementation::RopeNodePtr middle = Implementation::BuildTree(text);
            auto parts = Implementation::SplitTree(std::move(root), position);
            root = Implementation::JoinTrees(
                Implementation::JoinTrees(std::move(parts.first), std::move(middle)),
                std::move(parts.second));
        }

        /// <summary>删除从 position 开始的 count 个字符。</summary>
        /// <param name="position">起始下标，取值 [0, Length()]。</param>
        /// <param name="count">删除个数；超过剩余长度时裁剪到末尾。</param>
        /// <exception cref="ArgumentOutOfRangeException">position 大于 Length()。</exception>
        /// <remarks>
        /// 约定与 GapBuffer::Delete 一致：<c>Erase(Length(), n)</c> 是无操作，
        /// count 过大时删除到末尾即可，不抛异常，便于实现"删到行尾"。实际的
        /// 删除由两次 split 完成：被切掉的中间树在函数返回时由 unique_ptr
        /// 递归释放，不需要逐字符搬移。
        /// </remarks>
        void Erase(SizeType position, SizeType count)
        {
            const SizeType length = Length();
            if (position > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            if (count == 0 || position == length) { return; }

            const SizeType remaining = length - position;
            const SizeType removed = (count < remaining) ? count : remaining;

            auto first = Implementation::SplitTree(std::move(root), position);
            auto second = Implementation::SplitTree(std::move(first.second), removed);
            root = Implementation::JoinTrees(std::move(first.first), std::move(second.second));
        }

        /// <summary>把 [position, position + count) 替换为 text。</summary>
        /// <param name="position">起始下标，取值 [0, Length()]。</param>
        /// <param name="count">被替换的字符数；超过剩余长度时裁剪。</param>
        /// <param name="text">替换文本，按值拷贝；可为空（等价于删除）。</param>
        /// <exception cref="ArgumentOutOfRangeException">position 大于 Length()。</exception>
        /// <remarks>
        /// 一次 split 切出前缀，再一次 split 切掉旧内容，最后两次 join 接上
        /// 新文本与后缀。与 Erase 后再 Insert 等价，但少一次 O(log n) 的
        /// 切分/拼接。
        /// </remarks>
        void Replace(SizeType position, SizeType count, StringView text)
        {
            const SizeType length = Length();
            if (position > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }

            const SizeType remaining = length - position;
            const SizeType removed = (count < remaining) ? count : remaining;

            Implementation::RopeNodePtr middle = Implementation::BuildTree(text);
            auto first = Implementation::SplitTree(std::move(root), position);
            auto second = Implementation::SplitTree(std::move(first.second), removed);
            root = Implementation::JoinTrees(
                Implementation::JoinTrees(std::move(first.first), std::move(middle)),
                std::move(second.second));
        }

        // --------------------------------------------------------------------
        // 导出 / 查询
        // --------------------------------------------------------------------
        /// <summary>按中序把所有叶子拼成一个连续 String。</summary>
        /// <returns>完整文本；空 Rope 返回空串。</returns>
        /// <remarks>
        /// 使用显式栈而不是递归：虽然 AVL 高度只有 O(log n)，显式栈能让
        /// ToString 的栈用量与树高解耦，也便于以后替换平衡策略时不必担心
        /// 递归深度。一次 Reserve 后逐叶 Append，总成本 O(n)。
        /// </remarks>
        [[nodiscard]] String ToString() const
        {
            String result;
            if (!root) { return result; }

            result.Reserve(root->total);

            std::vector<const Implementation::RopeNode*> stack;
            stack.reserve(root->height);
            stack.push_back(root.get());

            while (!stack.empty())
            {
                const Implementation::RopeNode* node = stack.back();
                stack.pop_back();

                if (node->IsLeaf())
                {
                    result.Append(node->text.Data(), node->text.Length());
                }
                else
                {
                    // 逆序压栈，保证左孩子在栈顶先被访问（中序）。
                    stack.push_back(node->right.get());
                    stack.push_back(node->left.get());
                }
            }

            return result;
        }

        /// <summary>提取子串（返回拥有内存的 String，不是视图）。</summary>
        /// <param name="position">起始下标，取值 [0, Length()]。</param>
        /// <param name="count">字符数；超过剩余长度时裁剪。</param>
        /// <returns>子串；count 为 0 或 position==Length() 时返回空串。</returns>
        /// <exception cref="ArgumentOutOfRangeException">position 大于 Length()。</exception>
        /// <remarks>
        /// 沿树下降定位区间，只复制结果字符，不复制整棵树。若需要零拷贝，
        /// 请看文件头"为什么没有零拷贝 SubView"一节：本实现的叶子会被就地
        /// 修改，返回内部视图无法保证生命周期。
        /// </remarks>
        [[nodiscard]] String SubString(SizeType position, SizeType count) const
        {
            const SizeType length = Length();
            if (position > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }

            const SizeType remaining = length - position;
            const SizeType actual = (count < remaining) ? count : remaining;

            String result;
            result.Reserve(actual);
            if (actual > 0)
            {
                Implementation::CollectRange(root.get(), position, actual, result);
            }
            return result;
        }

        /// <summary>查找子串首次出现的位置。</summary>
        /// <param name="pattern">要查找的模式，可为空串。</param>
        /// <param name="from">起始搜索下标。</param>
        /// <returns>首次出现的下标；未找到返回 -1。</returns>
        /// <remarks>
        /// 语义对齐 std::string::find：from 超过 Length() 返回 -1；空模式在
        /// from &lt;= Length() 时返回 from。实现先把树扁平化为连续 String，
        /// 再做朴素的逐字符比较，最坏 O(n*m)。这是"正确性优先"的选择：
        /// 在 Rope 上逐结点跳转做匹配需要处理模式跨叶边界、回退等细节，
        /// 容易引入隐蔽错误；若未来有大文档上的高频查找需求，可以在叶子
        /// 序列上改用 KMP/BM，而不改变本接口。
        /// </remarks>
        [[nodiscard]] Int64 IndexOf(StringView pattern, SizeType from = 0) const
        {
            const SizeType length = Length();
            if (from > length) { return -1; }

            const SizeType patternLength = pattern.Length();
            if (patternLength == 0) { return static_cast<Int64>(from); }
            if (patternLength > length) { return -1; }

            const String flattened = ToString();
            const Char* haystack = flattened.Data();
            const Char* needle = pattern.Data();
            const SizeType last = length - patternLength;

            for (SizeType start = from; start <= last; ++start)
            {
                SizeType offset = 0;
                while (offset < patternLength && haystack[start + offset] == needle[offset])
                {
                    ++offset;
                }
                if (offset == patternLength)
                {
                    return static_cast<Int64>(start);
                }
            }
            return -1;
        }

        // --------------------------------------------------------------------
        // 清空 / 调优 / 调试
        // --------------------------------------------------------------------
        /// <summary>清空所有内容，释放整棵树。</summary>
        /// <remarks>
        /// 不保留容量：rope 的"容量"就是叶子，清空后保留空叶子没有意义。
        /// unique_ptr::reset 递归释放，深度 O(log n)。
        /// </remarks>
        void Clear() noexcept
        {
            root.reset();
        }

        /// <summary>与另一个 Rope 交换内容（O(1)，不复制字符）。</summary>
        /// <param name="other">另一个 Rope。</param>
        void Swap(Rope& other) noexcept
        {
            root.swap(other.root);
        }

        /// <summary>树高：空树 0，单叶 1。</summary>
        /// <returns>根结点缓存的 AVL 高度。</returns>
        /// <remarks>
        /// Height() 是测试平衡性的窗口：AVL 保证高度不超过
        /// 1.44 * log2(n + 2)，顺序追加 1 万个字符时应在十几层，而不会像
        /// 未平衡的链表那样达到上万层。
        /// </remarks>
        [[nodiscard]] SizeType Height() const noexcept
        {
            return root ? root->height : 0;
        }

        /// <summary>叶子数量。</summary>
        /// <returns>叶子个数；空树为 0。</returns>
        /// <remarks>
        /// 叶子数反映文本被切分的粒度。由于 Append/Prepend 会向边界叶子合并，
        /// 顺序追加 1 万字符不会得到 1 万个叶子，而是约 10 个（每个接近
        /// 1024 字符），可据此验证"小字符串合并"确实生效。
        /// </remarks>
        [[nodiscard]] SizeType LeafCount() const noexcept
        {
            return Implementation::CountLeaves(root.get());
        }

    private:
        /// <summary>树根；空 Rope 为 nullptr。</summary>
        Implementation::RopeNodePtr root;
    };

    /// <summary>交换两个 Rope（ADL 版本）。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    inline void Swap(Rope& left, Rope& right) noexcept
    {
        left.Swap(right);
    }
}  // namespace ASL::Collections
