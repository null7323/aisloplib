#pragma once

// ============================================================================
//  Extension/Trie.h
//  Trie —— 字节前缀树（自动补全、路由前缀、敏感词匹配）
//
//  说明
//  --------------------------------------------------------------------------
//    * 按 **UTF-8 字节** 建树：ASCII 与中文都能用，前缀查询按字节切分，
//      因此中文前缀若正好切在字符中间仍会匹配（这是字节 trie 的固有语义，
//      需要"字符级"精确语义时请先转成 UTF-32 再插入）。
//    * 值语义：Insert 重复词只算一次（Count 不增加）；Remove 会回收没有
//      其它词共用的分支；Collect(prefix) 返回该前缀下全部完整词。
//    * 内部节点用 ASL::Collections::Dictionary<Byte, Node*>，避免 std::vector
//      的 256 路稀疏浪费；节点由 Trie 自身 new/delete。
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <new>
#include <string>

namespace ASL::Text
{
    /// <summary>字节前缀树；不可拷贝（节点为独占所有权）。</summary>
    class Trie final
    {
    private:
        /// <summary>前缀树节点。</summary>
        struct Node
        {
            /// <summary>子分支（按字节索引）。</summary>
            Collections::Dictionary<Byte, Node*> children;
            /// <summary>是否构成完整词。</summary>
            bool terminal = false;

            /// <summary>构造空节点。</summary>
            Node() = default;

            /// <summary>递归释放子分支。</summary>
            ~Node()
            {
                for (auto it = children.Begin(); it != children.End(); ++it)
                {
                    delete it->Second;
                }
            }
        };

        /// <summary>根节点（始终存在）。</summary>
        Node* root_;
        /// <summary>不同词的个数。</summary>
        SizeType wordCount_;

        /// <summary>沿字节序列走到末端节点；不存在则 nullptr。</summary>
        /// <param name="text">字节序列。</param>
        /// <param name="length">长度。</param>
        /// <returns>末端节点或 nullptr。</returns>
        [[nodiscard]] Node* FindNode(const char* text, SizeType length) const noexcept
        {
            Node* current = root_;
            for (SizeType i = 0; i < length; ++i)
            {
                Node* const* slot = current->children.TryGetValue(static_cast<Byte>(
                    static_cast<unsigned char>(text[i])));
                if (slot == nullptr)
                {
                    return nullptr;
                }
                current = *slot;
            }
            return current;
        }

        /// <summary>DFS 收集子树里的完整词。</summary>
        /// <param name="node">起始节点。</param>
        /// <param name="prefix">已累积的前缀。</param>
        /// <param name="output">输出列表。</param>
        static void CollectFrom(Node* node, std::string& prefix, Collections::List<String>& output)
        {
            if (node->terminal)
            {
                output.Add(String(prefix.data(), prefix.size()));
            }
            for (auto it = node->children.Begin(); it != node->children.End(); ++it)
            {
                prefix.push_back(static_cast<char>(it->First));
                CollectFrom(it->Second, prefix, output);
                prefix.pop_back();
            }
        }

        /// <summary>递归删除：返回值表示当前节点是否可以被父节点摘除。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="text">剩余字节序列。</param>
        /// <param name="length">剩余长度。</param>
        /// <returns>当前节点已无子节点且不再是词尾时 true。</returns>
        static bool RemoveFrom(Node* node, const char* text, SizeType length)
        {
            if (length == 0)
            {
                if (!node->terminal)
                {
                    return false;
                }
                node->terminal = false;
            }
            else
            {
                const Byte key = static_cast<Byte>(static_cast<unsigned char>(text[0]));
                Node* const* slot = node->children.TryGetValue(key);
                if (slot == nullptr)
                {
                    return false;
                }
                Node* child = *slot;
                if (!RemoveFrom(child, text + 1, length - 1))
                {
                    return false;
                }
                (void)node->children.Remove(key);
                delete child;
            }
            return !node->terminal && node->children.IsEmpty();
        }

    public:
        /// <summary>构造空树。</summary>
        Trie()
            : root_(new Node())
            , wordCount_(0)
        {}

        /// <summary>析构并释放所有节点。</summary>
        ~Trie()
        {
            delete root_;
        }

        /// <summary>不可拷贝。</summary>
        Trie(const Trie&) = delete;

        /// <summary>不可拷贝赋值。</summary>
        Trie& operator=(const Trie&) = delete;

        /// <summary>移动构造（源树置空，析构安全）。</summary>
        /// <param name="other">源树。</param>
        Trie(Trie&& other) noexcept
            : root_(other.root_)
            , wordCount_(other.wordCount_)
        {
            other.root_ = new (std::nothrow) Node();
            other.wordCount_ = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源树。</param>
        /// <returns>自身引用。</returns>
        Trie& operator=(Trie&& other) noexcept
        {
            if (this != &other)
            {
                delete root_;
                root_ = other.root_;
                wordCount_ = other.wordCount_;
                other.root_ = new (std::nothrow) Node();
                other.wordCount_ = 0;
            }
            return *this;
        }

        /// <summary>插入一个词；重复插入不改变树。</summary>
        /// <param name="word">词（UTF-8 字节序列）。</param>
        /// <returns>首次插入返回 true。</returns>
        bool Insert(StringView word)
        {
            Node* current = root_;
            for (SizeType i = 0; i < word.Length(); ++i)
            {
                const Byte key = static_cast<Byte>(static_cast<unsigned char>(word[i]));
                Node* const* slot = current->children.TryGetValue(key);
                Node* child = nullptr;
                if (slot == nullptr)
                {
                    child = new (std::nothrow) Node();
                    if (child == nullptr)
                    {
                        return false;
                    }
                    current->children.Add(key, child);
                }
                else
                {
                    child = *slot;
                }
                current = child;
            }
            if (current->terminal)
            {
                return false;
            }
            current->terminal = true;
            ++wordCount_;
            return true;
        }

        /// <summary>判断完整词是否存在。</summary>
        /// <param name="word">词。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(StringView word) const
        {
            Node* node = FindNode(word.Data(), word.Length());
            return node != nullptr && node->terminal;
        }

        /// <summary>判断是否存在以 prefix 开头的词。</summary>
        /// <param name="prefix">前缀。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool StartsWith(StringView prefix) const
        {
            return FindNode(prefix.Data(), prefix.Length()) != nullptr;
        }

        /// <summary>删除一个完整词；不存在的词返回 false。</summary>
        /// <param name="word">词。</param>
        /// <returns>删除成功时 true。</returns>
        bool Remove(StringView word)
        {
            Node* node = FindNode(word.Data(), word.Length());
            if (node == nullptr || !node->terminal)
            {
                return false;
            }
            (void)RemoveFrom(root_, word.Data(), word.Length());
            --wordCount_;
            return true;
        }

        /// <summary>收集以 prefix 开头的全部完整词（顺序按字节字典序，不保证稳定）。</summary>
        /// <param name="prefix">前缀；空前缀返回全部词。</param>
        /// <returns>词列表。</returns>
        [[nodiscard]] Collections::List<String> Collect(StringView prefix) const
        {
            Collections::List<String> output;
            Node* node = FindNode(prefix.Data(), prefix.Length());
            if (node == nullptr)
            {
                return output;
            }
            std::string accumulated(prefix.Data() ? prefix.Data() : "", prefix.Length());
            CollectFrom(node, accumulated, output);
            return output;
        }

        /// <summary>返回 text 的最长词典前缀；没有匹配返回空串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长前缀。</returns>
        [[nodiscard]] String LongestPrefix(StringView text) const
        {
            Node* current = root_;
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                Node* const* slot = current->children.TryGetValue(static_cast<Byte>(
                    static_cast<unsigned char>(text[i])));
                if (slot == nullptr)
                {
                    break;
                }
                current = *slot;
                if (current->terminal)
                {
                    best = i + 1;
                }
            }
            return String(text.Data(), best);
        }

        /// <summary>不同词的个数。</summary>
        /// <returns>词数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return wordCount_;
        }

        /// <summary>是否为空树。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return wordCount_ == 0;
        }

        /// <summary>清空全部词但保留根节点。</summary>
        void Clear()
        {
            delete root_;
            root_ = new (std::nothrow) Node();
            wordCount_ = 0;
        }
    };
}
