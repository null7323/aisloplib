#pragma once

// ============================================================================
//  ASL/Collections/RadixTree.h
//  RadixTree<T> —— 字符串键的压缩前缀树（Patricia/Radix trie）
//
//  设计
//  --------------------------------------------------------------------------
//  每条边保存一段字符串标签而不是单个字符；只有一个孩子的非终点节点会被
//  合并，因此节点数与"键的条数"同阶而不是与总字符数同阶。子节点按首字符
//  存入 std::map，节点的所有权由 std::unique_ptr 独占：析构即整树释放，
//  不引入 GC / SharedPointer / 引用计数等额外开销（符合项目约定）。
//
//  与既有模块的分工
//  --------------------------------------------------------------------------
//    SortedDictionary<String, T>  按完整键排序，前缀查询要遍历全部键；
//    RadixTree<T>                 前缀查询只走前缀所在的子树，O(前缀长度 +
//                                 子树大小)，并以字典序返回结果。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 键是字节序列 ASL::StringView（char）；不对 UTF-8 做解码，按字符值比较；
//  * 支持空键：空键就是根节点的终值，可与普通键共存；
//  * 重复 Insert 同一键会更新值并返回 false，Count 不变；
//  * Remove 后自动合并只有一个孩子的非终点节点，保持树始终压缩；
//  * KeysWithPrefix 按字典序（ASL::StringView::Compare）返回完整键；
//  * T 只需可拷贝/可移动构造与赋值，不要求默认构造。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "List.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>
    /// 压缩前缀树：以字符串为键、T 为值，支持插入、查询、删除与字典序前缀枚举。
    /// </summary>
    /// <typeparam name="T">值类型，需可拷贝或移动。</typeparam>
    /// <remarks>
    /// 插入与查询的复杂度为 O(|key|)（哈希表/有序映射的常数因子），前缀枚举为
    /// O(|prefix| + 命中子树的键数 + 结果排序)。空键合法，对应根节点的终值。
    /// 节点使用 std::unique_ptr 独占所有权，析构时自动递归释放，不使用 GC 或
    /// 引用计数指针。
    /// </remarks>
    template <typename T>
    class RadixTree final
    {
    private:
        /// <summary>键的字符类型（ASL::String 为 char 序列）。</summary>
        using Char = typename StringView::CharacterType;

        /// <summary>按无符号字符值比较首字符，避免 char 的符号性影响字典序。</summary>
        struct CharLess
        {
            /// <summary>比较两个字符的无符号值。</summary>
            /// <param name="left">左侧字符。</param>
            /// <param name="right">右侧字符。</param>
            /// <returns>left 的无符号值小于 right 时返回 true。</returns>
            [[nodiscard]] bool operator()(Char left, Char right) const noexcept
            {
                return static_cast<unsigned char>(left) < static_cast<unsigned char>(right);
            }
        };

        /// <summary>树节点：一条入边标签、一组按首字符索引的子节点、可选的终值。</summary>
        struct Node
        {
            /// <summary>从父节点到本节点的边标签；根节点为空。</summary>
            String Edge;
            /// <summary>子节点表，键为 Edge 的首字符。</summary>
            std::map<Char, std::unique_ptr<Node>, CharLess> Children;
            /// <summary>是否有某个键恰好在本节点结束。</summary>
            bool IsTerminal = false;
            /// <summary>本节点结束的键所对应的值；非终点节点为空。</summary>
            std::optional<T> Value;

            /// <summary>函数 <c>Node</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            Node() = default;

            /// <summary>按入边标签构造节点。</summary>
            /// <param name="edge">入边标签，根节点传空串。</param>
            explicit Node(String edge)
                : Edge(std::move(edge))
            {}
        };

        /// <summary>根节点：代表空键，本身没有入边。</summary>
        Node root_;
        /// <summary>当前存储的键数（终值节点个数）。</summary>
        SizeType count_ = 0;

        /// <summary>分配一个带入边标签的节点。</summary>
        /// <param name="edge">入边标签。</param>
        /// <returns>节点独占指针。</returns>
        [[nodiscard]] static std::unique_ptr<Node> MakeNode(String edge)
        {
            return std::make_unique<Node>(std::move(edge));
        }

        /// <summary>
        /// 沿 key 逐边下行，返回键完整匹配的节点；不匹配返回 nullptr。
        /// </summary>
        /// <param name="root">开始下行的节点（通常是根）。</param>
        /// <param name="key">待匹配的键。</param>
        /// <param name="path">可选，记录从 root 起经过的每个节点，供删除时向上压缩。</param>
        /// <returns>键终点节点，或 nullptr。</returns>
        template <typename TNode>
        [[nodiscard]] static TNode* Locate(TNode* root, StringView key,
                                           std::vector<TNode*>* path = nullptr)
        {
            TNode* current = root;
            StringView remaining = key;
            while (!remaining.IsEmpty())
            {
                const auto found = current->Children.find(remaining[0]);
                if (found == current->Children.end())
                {
                    return nullptr;
                }

                TNode* child = found->second.get();
                const StringView edge(child->Edge.Data(), child->Edge.Length());
                if (remaining.Length() < edge.Length() || !remaining.StartsWith(edge))
                {
                    return nullptr;
                }

                if (path != nullptr)
                {
                    path->push_back(child);
                }
                remaining = remaining.SubView(edge.Length());
                current = child;
            }
            return current;
        }

        /// <summary>深度优先收集子树中所有终点的完整键。</summary>
        /// <param name="node">子树根。</param>
        /// <param name="prefix">从整棵树根到 node 的累积键。</param>
        /// <param name="output">结果累加器。</param>
        static void CollectKeys(const Node* node, const String& prefix,
                                Collections::List<String>& output)
        {
            if (node->IsTerminal)
            {
                output.Add(prefix);
            }
            for (const auto& entry : node->Children)
            {
                CollectKeys(entry.second.get(), prefix + entry.second->Edge, output);
            }
        }

        /// <summary>对结果按字符值字典序排序。</summary>
        /// <param name="keys">待排序的键列表，原地修改。</param>
        static void SortLexicographically(Collections::List<String>& keys)
        {
            std::sort(keys.Begin(), keys.End(),
                      [](const String& left, const String& right)
                      {
                          return StringView(left.Data(), left.Length())
                              .Compare(StringView(right.Data(), right.Length())) < 0;
                      });
        }

    public:
        /// <summary>构造空树。</summary>
        /// <remarks>根节点同时是空键的候选终点，初始不是终点。</remarks>
        RadixTree() = default;

        /// <summary>析构时由 unique_ptr 逐层释放所有节点，不依赖 GC。</summary>
        ~RadixTree() = default;

        /// <summary>插入或更新一个键值。</summary>
        /// <param name="key">键视图；可以是空视图，表示空键。</param>
        /// <param name="value">要存入的值，按拷贝写入。</param>
        /// <returns>新键返回 true；键已存在（值被更新）返回 false。</returns>
        /// <remarks>插入过程中若新键与已有边只有部分公共前缀，会把该边拆成两个节点。</remarks>
        bool Insert(StringView key, const T& value)
        {
            Node* current = &root_;
            StringView remaining = key;

            while (!remaining.IsEmpty())
            {
                const Char head = remaining[0];
                auto found = current->Children.find(head);
                if (found == current->Children.end())
                {
                    auto leaf = MakeNode(String(remaining.Data(), remaining.Length()));
                    leaf->IsTerminal = true;
                    leaf->Value = value;
                    current->Children.emplace(head, std::move(leaf));
                    ++count_;
                    return true;
                }

                Node* child = found->second.get();
                const StringView edge(child->Edge.Data(), child->Edge.Length());
                const SizeType limit = edge.Length() < remaining.Length()
                                           ? edge.Length() : remaining.Length();
                SizeType common = 0;
                while (common < limit && edge[common] == remaining[common])
                {
                    ++common;
                }

                if (common < edge.Length())
                {
                    // 拆边：公共前缀成为中间节点，原节点挂到它下面。
                    auto middle = MakeNode(String(edge.Data(), common));
                    child->Edge = String(edge.Data() + common, edge.Length() - common);
                    const Char tailHead = child->Edge[0];
                    std::unique_ptr<Node> tail = std::move(found->second);
                    current->Children.erase(found);
                    middle->Children.emplace(tailHead, std::move(tail));
                    found = current->Children.emplace(head, std::move(middle)).first;
                    child = found->second.get();
                }

                remaining = remaining.SubView(common);
                current = child;
            }

            const bool isNew = !current->IsTerminal;
            if (isNew)
            {
                current->IsTerminal = true;
                ++count_;
            }
            current->Value = value;
            return isNew;
        }

        /// <summary>查询键值。</summary>
        /// <param name="key">键视图，可为空视图。</param>
        /// <param name="out">命中时写入对应的值；未命中时不改动。</param>
        /// <returns>键存在返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGet(StringView key, T& out) const
        {
            const Node* node = Locate(&root_, key);
            if (node == nullptr || !node->IsTerminal)
            {
                return false;
            }
            out = *node->Value;
            return true;
        }

        /// <summary>删除一个键，并在删除后合并多余的单孩子节点。</summary>
        /// <param name="key">键视图，可为空视图（删除空键）。</param>
        /// <returns>键原本存在返回 true；不存在返回 false，树不变。</returns>
        bool Remove(StringView key)
        {
            std::vector<Node*> path;
            Node* target = Locate(&root_, key, &path);
            if (target == nullptr || !target->IsTerminal)
            {
                return false;
            }

            target->IsTerminal = false;
            target->Value.reset();
            --count_;

            // 自底向上：先删掉空的非终点节点，再让"仅有一个孩子且自身非终点"
            // 的父节点与孩子合并，维持压缩前缀树的不变式。
            for (SizeType i = path.size(); i > 0; --i)
            {
                Node* node = path[i - 1];
                Node* parent = (i >= 2) ? path[i - 2] : &root_;

                if (node->Children.empty() && !node->IsTerminal)
                {
                    parent->Children.erase(node->Edge[0]);
                    continue;
                }

                if (parent != &root_ && !parent->IsTerminal && parent->Children.size() == 1)
                {
                    std::unique_ptr<Node> only = std::move(parent->Children.begin()->second);
                    parent->Children.clear();
                    parent->Edge += only->Edge;
                    parent->IsTerminal = only->IsTerminal;
                    parent->Value = std::move(only->Value);
                    parent->Children = std::move(only->Children);
                }
            }
            return true;
        }

        /// <summary>判断键是否存在。</summary>
        /// <param name="key">键视图，可为空视图。</param>
        /// <returns>存在终值返回 true。</returns>
        [[nodiscard]] bool Contains(StringView key) const
        {
            const Node* node = Locate(&root_, key);
            return node != nullptr && node->IsTerminal;
        }

        /// <summary>返回当前键数。</summary>
        /// <returns>树中终点节点个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>枚举所有以 prefix 开头的键。</summary>
        /// <param name="prefix">前缀视图；空视图表示枚举全部键。</param>
        /// <returns>完整键的列表，按字典序排列。</returns>
        /// <remarks>前缀可落在某条边的中间；此时仍会列出该边子树下的全部键。</remarks>
        [[nodiscard]] Collections::List<String> KeysWithPrefix(StringView prefix) const
        {
            Collections::List<String> keys;
            const Node* start = &root_;
            String matched;
            StringView remaining = prefix;
            bool matchedPrefix = true;

            while (!remaining.IsEmpty())
            {
                const auto found = start->Children.find(remaining[0]);
                if (found == start->Children.end())
                {
                    matchedPrefix = false;
                    break;
                }

                const Node* child = found->second.get();
                const StringView edge(child->Edge.Data(), child->Edge.Length());
                const SizeType limit = edge.Length() < remaining.Length()
                                           ? edge.Length() : remaining.Length();
                SizeType common = 0;
                while (common < limit && edge[common] == remaining[common])
                {
                    ++common;
                }
                if (common == 0)
                {
                    matchedPrefix = false;
                    break;
                }

                // matched 始终表示 start 的完整键：即使前缀只匹配了边的一部分，
                // 也要把整条边计入，否则枚举结果会丢掉该边未匹配的尾部。
                matched += child->Edge;
                if (common < edge.Length())
                {
                    // 区分两种情况：
                    //  * 前缀已耗尽（common == remaining.Length()）：前缀落在边中间，
                    //    整棵子树都满足条件；
                    //  * 前缀还有剩余（common < remaining.Length()）：边与前缀在
                    //    common 处字符不同，属于不匹配，结果应为空。
                    if (common < remaining.Length())
                    {
                        matchedPrefix = false;
                    }
                    else
                    {
                        start = child;
                    }
                    break;
                }

                remaining = remaining.SubView(common);
                start = child;
            }

            if (matchedPrefix)
            {
                CollectKeys(start, matched, keys);
                SortLexicographically(keys);
            }
            return keys;
        }

        /// <summary>清空整棵树（含空键），键数归零。</summary>
        void Clear()
        {
            root_.Children.clear();
            root_.Edge = String();
            root_.IsTerminal = false;
            root_.Value.reset();
            count_ = 0;
        }
    };
}
