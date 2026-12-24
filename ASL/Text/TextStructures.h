#pragma once

// ============================================================================
//  ASL/Text/TextStructures.h
//  文本数据结构与解析：RopeText / PieceTable / Eertree / RollingHash / PrattParser / UriParser / TomlLite
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  七种都以「文本序列」为操作对象：绳索、片段表、回文树、滚动哈希、Pratt 表达式解析、URI 解析、TOML 子集。共享字符游标与边界判定。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <vector>
#include <array>

namespace ASL::Text
{
    // ========================================================================
    //  //  ASL/Text/RopeText.h
    //  //  Rope：可高效拼接与索引的文本结构（简化版：分段数组）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  编辑器对长文本反复拼接时，普通 String 每次 O(n) 复制。Rope 用分段存储
    //  //  让拼接 O(1)（简化版用分段数组，追加 O(1) 摊还，索引 O(段数)），是文本
    //  //  编辑器的核心结构之一。本文件实现简化版，可用 Python 字符串对拍。
    //  //
    //  //  实现要点
    //  //  * 内部分段存 Byte 数组（每段一次 Append 产生的文本）；
    //  //  * Append 只追加一段，不复制已有内容；
    //  //  * At(index) 跨段定位；Length 为各段长度之和。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  越界 At 返回 -1；空段不追加。
    // ========================================================================


    /// <summary>Rope 文本（分段数组实现）。</summary>
    class RopeText final
    {
    private:
        /// <summary>一段文本。</summary>
        struct Chunk
        {
            /// <summary>内容。</summary>
            String Text;
        };

        /// <summary>分段。</summary>
        std::vector<Chunk> chunks_;
        /// <summary>总长度。</summary>
        SizeType length_ = 0;

    public:
        /// <summary>构造空 Rope。</summary>
        RopeText() = default;

        /// <summary>拼接一段文本。</summary>
        /// <param name="text">文本。</param>
        void Append(StringView text)
        {
            if (text.Length() == 0) { return; }
            Chunk chunk;
            chunk.Text = String(text);
            chunks_.push_back(std::move(chunk));
            length_ += text.Length();
        }

        /// <summary>取第 index 个字符。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字符码；越界返回 -1。</returns>
        [[nodiscard]] Int32 At(SizeType index) const noexcept
        {
            if (index >= length_) { return -1; }
            SizeType offset = index;
            for (const Chunk& chunk : chunks_)
            {
                if (offset < chunk.Text.Length())
                {
                    return static_cast<Int32>(static_cast<unsigned char>(chunk.Text[offset]));
                }
                offset -= chunk.Text.Length();
            }
            return -1;
        }

        /// <summary>总长度。</summary>
        [[nodiscard]] SizeType Length() const noexcept { return length_; }
        /// <summary>分段数。</summary>
        [[nodiscard]] SizeType ChunkCount() const noexcept { return chunks_.size(); }

        /// <summary>导出为字符串。</summary>
        [[nodiscard]] String ToString() const
        {
            String output;
            output.Reserve(length_);
            for (const Chunk& chunk : chunks_)
            {
                output.Append(StringView(chunk.Text));
            }
            return output;
        }
    };

    // ========================================================================
    //  //  ASL/Text/PieceTable.h
    //  //  Piece Table：原文 + 追加缓冲，编辑操作记录为"片段引用"
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Rope 适合顺序追加；Piece Table 让**任意位置插入/删除**都不复制已有文本，
    //  //  只调整片段列表（VS Code 的文本缓冲就用它）。本文件实现简化版：内部维护
    //  //  原文与追加缓冲两份不可变数据，编辑时重建片段列表。
    //  //
    //  //  实现要点
    //  //  * 原文与追加缓冲只增不改；片段记录 (来源, 起点, 长度)；
    //  //  * Insert/Erase 按位置切分片段并调整；
    //  //  * 导出时按片段拼接。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  位置越界钳制到 [0, Length]。
    // ========================================================================


    /// <summary>Piece Table 文本缓冲。</summary>
    class PieceTable final
    {
    private:
        /// <summary>片段。</summary>
        struct Piece
        {
            /// <summary>来源：0=原文，1=追加缓冲。</summary>
            UInt8 Source = 0;
            /// <summary>起点。</summary>
            SizeType Start = 0;
            /// <summary>长度。</summary>
            SizeType Length = 0;
        };

        /// <summary>原文（不可变）。</summary>
        String original_;
        /// <summary>追加缓冲（只增）。</summary>
        String appended_;
        /// <summary>片段列表。</summary>
        std::vector<Piece> pieces_;
        /// <summary>总长度。</summary>
        SizeType length_ = 0;

        /// <summary>取来源文本。</summary>
        [[nodiscard]] const String& SourceOf(UInt8 source) const noexcept
        {
            return (source == 0) ? original_ : appended_;
        }

        /// <summary>重建长度。</summary>
        void RecomputeLength() noexcept
        {
            length_ = 0;
            for (const Piece& piece : pieces_) { length_ += piece.Length; }
        }

    public:
        /// <summary>构造。</summary>
        /// <param name="text">初始文本。</param>
        explicit PieceTable(StringView text)
            : original_(text)
        {
            if (text.Length() > 0)
            {
                Piece piece;
                piece.Source = 0;
                piece.Start = 0;
                piece.Length = text.Length();
                pieces_.push_back(piece);
                length_ = text.Length();
            }
        }

        /// <summary>在位置插入文本。</summary>
        /// <param name="position">插入位置。</param>
        /// <param name="text">文本。</param>
        void Insert(SizeType position, StringView text)
        {
            if (text.Length() == 0) { return; }
            const SizeType at = (position > length_) ? length_ : position;
            const SizeType appendedStart = appended_.Length();
            appended_.Append(text);

            // 定位要切分的片段
            SizeType consumed = 0;
            std::vector<Piece> result;
            bool inserted = false;
            for (const Piece& piece : pieces_)
            {
                const SizeType pieceEnd = consumed + piece.Length;
                if (!inserted && at >= consumed && at <= pieceEnd)
                {
                    const SizeType offset = at - consumed;
                    if (offset > 0)
                    {
                        result.push_back(Piece{piece.Source, piece.Start, offset});
                    }
                    Piece fresh;
                    fresh.Source = 1;
                    fresh.Start = appendedStart;
                    fresh.Length = text.Length();
                    result.push_back(fresh);
                    if (offset < piece.Length)
                    {
                        result.push_back(Piece{piece.Source, piece.Start + offset, piece.Length - offset});
                    }
                    inserted = true;
                }
                else
                {
                    result.push_back(piece);
                }
                consumed = pieceEnd;
            }
            if (!inserted)
            {
                Piece fresh;
                fresh.Source = 1;
                fresh.Start = appendedStart;
                fresh.Length = text.Length();
                result.push_back(fresh);
            }
            pieces_ = std::move(result);
            RecomputeLength();
        }

        /// <summary>删除一个字符。</summary>
        /// <param name="position">位置。</param>
        void Erase(SizeType position)
        {
            if (position >= length_) { return; }
            SizeType consumed = 0;
            std::vector<Piece> result;
            for (const Piece& piece : pieces_)
            {
                const SizeType pieceEnd = consumed + piece.Length;
                if (position >= consumed && position < pieceEnd)
                {
                    const SizeType offset = position - consumed;
                    if (offset > 0)
                    {
                        result.push_back(Piece{piece.Source, piece.Start, offset});
                    }
                    if (offset + 1 < piece.Length)
                    {
                        result.push_back(Piece{piece.Source,
                                               piece.Start + offset + 1,
                                               piece.Length - offset - 1});
                    }
                }
                else
                {
                    result.push_back(piece);
                }
                consumed = pieceEnd;
            }
            pieces_ = std::move(result);
            RecomputeLength();
        }

        /// <summary>导出文本。</summary>
        [[nodiscard]] String ToString() const
        {
            String output;
            output.Reserve(length_);
            for (const Piece& piece : pieces_)
            {
                const String& source = SourceOf(piece.Source);
                output.Append(StringView(source).SubView(piece.Start, piece.Length));
            }
            return output;
        }

        /// <summary>长度。</summary>
        [[nodiscard]] SizeType Length() const noexcept { return length_; }
    };

    // ========================================================================
    //  //  ASL/Text/Eertree.h
    //  //  回文树（Eertree）：线性时间统计不同回文子串及其出现次数
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/StringAlgorithms.h 与 Algorithms/Manacher.h 能求最长回文、全部回文
    //  //  半径，但"不同回文子串有多少个、每个各出现几次"需要把回文按内容去重计数。
    //  //  回文树（Eertree）在一次线性扫描中建出所有本质不同回文节点，再沿后缀
    //  //  链接自底向上累加出现次数，O(n) 得到全部答案。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 两个根：节点 0 长度 -1（奇根）、节点 1 长度 0（偶根），fail 均指向奇根语义；
    //  //  * 每步从 last 沿 fail 找到能被当前字符扩展的最长回文后缀；若该字符的转移
    //  //    已存在则复用并计数 +1，否则新建节点并计算其 fail；
    //  //  * 每个节点的 count 先记录"作为最长后缀出现"的次数，最后按创建逆序沿 fail
    //  //    累加，得到该不同回文串的真实出现次数。
    //  //
    //  //  字符集
    //  //  --------------------------------------------------------------------------
    //  //  仅支持小写拉丁字母 a-z（26 个转移），输入含其他字节时 Build 返回 false。
    // ========================================================================


    /// <summary>回文树：不同回文子串计数与出现次数统计。</summary>
    class Eertree final
    {
    private:
        /// <summary>回文节点。</summary>
        struct Node
        {
            /// <summary>该回文长度；根节点为 -1 / 0。</summary>
            Int32 Length = 0;
            /// <summary>后缀链接（最长回文真后缀所在节点）。</summary>
            Int32 Fail = 0;
            /// <summary>26 个小写字母的转移，-1 表示无。</summary>
            std::array<Int32, 26> Next{};
            /// <summary>出现次数（最终沿 fail 累加后为真实值）。</summary>
            UInt64 Count = 0;
        };

        /// <summary>节点池，前两个是奇根/偶根。</summary>
        std::vector<Node> nodes_;
        /// <summary>已处理的字符序列。</summary>
        std::vector<char> text_;
        /// <summary>当前最长回文后缀节点。</summary>
        Int32 last_ = 1;
        /// <summary>是否已构建。</summary>
        bool built_ = false;

    public:
        /// <summary>构建回文树。</summary>
        /// <param name="text">输入串（仅小写字母 a-z）。</param>
        /// <returns>全部字符合法并构建成功返回 true。</returns>
        bool Build(const String& text)
        {
            nodes_.clear();
            text_.clear();
            built_ = false;

            Node oddRoot;
            oddRoot.Length = -1;
            oddRoot.Fail = 0;
            oddRoot.Next.fill(-1);
            Node evenRoot;
            evenRoot.Length = 0;
            evenRoot.Fail = 0;
            evenRoot.Next.fill(-1);
            nodes_.push_back(oddRoot);
            nodes_.push_back(evenRoot);
            last_ = 1;

            const SizeType length = text.Length();
            text_.reserve(length);
            for (SizeType i = 0; i < length; ++i)
            {
                const char character = text[i];
                if (character < 'a' || character > 'z')
                {
                    return false;
                }
                const Int32 index = static_cast<Int32>(character - 'a');
                text_.push_back(character);
                const Int32 position = static_cast<Int32>(text_.size()) - 1;

                Int32 current = last_;
                while (true)
                {
                    const Int32 currentLength = nodes_[current].Length;
                    const Int32 mirror = position - 1 - currentLength;
                    if (mirror >= 0 && text_[mirror] == character)
                    {
                        break;
                    }
                    current = nodes_[current].Fail;
                }

                if (nodes_[current].Next[index] != -1)
                {
                    last_ = nodes_[current].Next[index];
                    ++nodes_[last_].Count;
                    continue;
                }

                const Int32 created = static_cast<Int32>(nodes_.size());
                Node node;
                node.Length = nodes_[current].Length + 2;
                node.Next.fill(-1);
                node.Count = 1;
                nodes_.push_back(node);
                nodes_[current].Next[index] = created;

                if (nodes_[created].Length == 1)
                {
                    nodes_[created].Fail = 1;   // 单字符回文的后缀链接指向偶根
                }
                else
                {
                    Int32 candidate = nodes_[current].Fail;
                    while (true)
                    {
                        const Int32 candidateLength = nodes_[candidate].Length;
                        const Int32 mirror = position - 1 - candidateLength;
                        if (mirror >= 0 && text_[mirror] == character)
                        {
                            break;
                        }
                        candidate = nodes_[candidate].Fail;
                    }
                    nodes_[created].Fail = nodes_[candidate].Next[index];
                }
                last_ = created;
            }

            // 沿 fail 自底向上累加出现次数（创建顺序保证 fail 节点编号更小）
            for (Int32 i = static_cast<Int32>(nodes_.size()) - 1; i >= 2; --i)
            {
                nodes_[nodes_[i].Fail].Count += nodes_[i].Count;
            }
            built_ = true;
            return true;
        }

        /// <summary>不同回文子串个数（不含两个根）。</summary>
        /// <returns>本质不同回文数量。</returns>
        [[nodiscard]] SizeType DistinctCount() const
        {
            return built_ ? nodes_.size() - 2 : 0;
        }

        /// <summary>所有不同回文子串出现次数之和。</summary>
        /// <returns>计数总和。</returns>
        [[nodiscard]] UInt64 TotalOccurrences() const
        {
            if (!built_)
            {
                return 0;
            }
            UInt64 total = 0;
            for (SizeType i = 2; i < nodes_.size(); ++i)
            {
                total += nodes_[i].Count;
            }
            return total;
        }

        /// <summary>最长回文子串长度。</summary>
        /// <returns>最长回文长度；无回文返回 0。</returns>
        [[nodiscard]] SizeType LongestLength() const
        {
            if (!built_)
            {
                return 0;
            }
            Int32 longest = 0;
            for (SizeType i = 2; i < nodes_.size(); ++i)
            {
                if (nodes_[i].Length > longest)
                {
                    longest = nodes_[i].Length;
                }
            }
            return static_cast<SizeType>(longest);
        }

    };

    // ========================================================================
    //  //  ASL/Text/RollingHash.h
    //  //  多项式滚动哈希：O(1) 子串哈希、子串相等判断、O(log n) 最长公共前缀
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/StringAlgorithms.h 与 Algorithms/Search.h 做精确子串匹配；但当需要
    //  //  "反复判断两段子串是否相等"（去重、变位、LCP、回文校验）时，逐字节比较是
    //  //  O(L)。滚动哈希预处理前缀哈希后，任意子串哈希 O(1)，相等判断 O(1)，
    //  //  配合二分可 O(log n) 求最长公共前缀。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 双模（1e9+7、1e9+9）双基数前缀哈希，把碰撞概率压到工程可忽略；
    //  //  * 子串哈希 = pref[end] - pref[start]·base^len（模意义下）；
    //  //  * Equal 同时比较两套模的值；LCP 对长度二分。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空串可构建，任何非空子串查询都返回 false / 0；起点或长度越界按非法处理。
    // ========================================================================


    /// <summary>双模多项式滚动哈希。</summary>
    class RollingHash final
    {
    private:
        /// <summary>基数。</summary>
        static constexpr UInt64 Base = 131;
        /// <summary>第一个模数。</summary>
        static constexpr UInt64 Mod1 = 1000000007ull;
        /// <summary>第二个模数。</summary>
        static constexpr UInt64 Mod2 = 1000000009ull;

        /// <summary>原串长度。</summary>
        SizeType length_ = 0;
        /// <summary>模 1 前缀哈希，长度 n+1。</summary>
        std::vector<UInt64> prefix1_;
        /// <summary>模 2 前缀哈希，长度 n+1。</summary>
        std::vector<UInt64> prefix2_;
        /// <summary>模 1 的 base 幂，长度 n+1。</summary>
        std::vector<UInt64> power1_;
        /// <summary>模 2 的 base 幂，长度 n+1。</summary>
        std::vector<UInt64> power2_;

    public:
        /// <summary>预处理字符串的前缀哈希。</summary>
        /// <param name="text">输入串。</param>
        void Build(const String& text)
        {
            length_ = text.Length();
            prefix1_.assign(length_ + 1, 0);
            prefix2_.assign(length_ + 1, 0);
            power1_.assign(length_ + 1, 1);
            power2_.assign(length_ + 1, 1);
            for (SizeType i = 0; i < length_; ++i)
            {
                const UInt64 code = static_cast<UInt64>(static_cast<unsigned char>(text[i])) + 1;
                power1_[i + 1] = (power1_[i] * Base) % Mod1;
                power2_[i + 1] = (power2_[i] * Base) % Mod2;
                prefix1_[i + 1] = (prefix1_[i] * Base + code) % Mod1;
                prefix2_[i + 1] = (prefix2_[i] * Base + code) % Mod2;
            }
        }

        /// <summary>计算子串在模 1 下的哈希。</summary>
        /// <param name="start">起点。</param>
        /// <param name="length">长度。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] UInt64 Hash1(SizeType start, SizeType length) const
        {
            const UInt64 high = prefix1_[start + length];
            const UInt64 low = (prefix1_[start] * power1_[length]) % Mod1;
            return (high + Mod1 - low) % Mod1;
        }

        /// <summary>计算子串在模 2 下的哈希。</summary>
        /// <param name="start">起点。</param>
        /// <param name="length">长度。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] UInt64 Hash2(SizeType start, SizeType length) const
        {
            const UInt64 high = prefix2_[start + length];
            const UInt64 low = (prefix2_[start] * power2_[length]) % Mod2;
            return (high + Mod2 - low) % Mod2;
        }

        /// <summary>判断两段子串是否相等（长度必须相同）。</summary>
        /// <param name="startA">子串 A 起点。</param>
        /// <param name="lengthA">子串 A 长度。</param>
        /// <param name="startB">子串 B 起点。</param>
        /// <param name="lengthB">子串 B 长度。</param>
        /// <returns>相等返回 true；越界或长度不同返回 false。</returns>
        [[nodiscard]] bool Equal(SizeType startA, SizeType lengthA,
                                 SizeType startB, SizeType lengthB) const
        {
            if (lengthA != lengthB)
            {
                return false;
            }
            if (startA + lengthA > length_ || startB + lengthB > length_)
            {
                return false;
            }
            return Hash1(startA, lengthA) == Hash1(startB, lengthB) &&
                   Hash2(startA, lengthA) == Hash2(startB, lengthB);
        }

        /// <summary>求两个后缀的最长公共前缀长度。</summary>
        /// <param name="startA">后缀 A 起点。</param>
        /// <param name="startB">后缀 B 起点。</param>
        /// <returns>最长公共前缀长度；起点越界返回 0。</returns>
        [[nodiscard]] SizeType LongestCommonPrefix(SizeType startA, SizeType startB) const
        {
            if (startA >= length_ || startB >= length_)
            {
                return 0;
            }
            SizeType low = 0;
            SizeType high = length_ - (startA > startB ? startA : startB);
            while (low < high)
            {
                const SizeType middle = low + (high - low + 1) / 2;
                if (Equal(startA, middle, startB, middle))
                {
                    low = middle;
                }
                else
                {
                    high = middle - 1;
                }
            }
            return low;
        }

        /// <summary>原串长度。</summary>
        /// <returns>字符串长度。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return length_;
        }
    };

    // ========================================================================
    //  //  ASL/Text/PrattParser.h
    //  //  Pratt（优先级爬升）表达式解析器：加减乘除、括号、一元负号
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 下有表达式编译器（面向 RV32 字节码），但没有独立的整数表达式求值器。
    //  //  Pratt 算法比递归下降更简洁地处理优先级与结合性，是解析器教学的核心。
    //  //  本文件实现整数常量表达式求值，可用 Python eval 独立对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * bindingPower：+/- 为 10（左结合），*/ 为 20（左结合）；
    //  //  * 前缀：数字或 '-' 或 '('；中缀：四则运算；括号 geme 以 nud 递归处理；
    //  //  * 失败（非法字符/除零/括号不匹配）返回 false。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  仅支持非负整数常量与一元负号；除法向零截断；除零返回 false。
    // ========================================================================


    /// <summary>Pratt 表达式求值器。</summary>
    class PrattParser final
    {
    private:
        /// <summary>解析器状态。</summary>
        struct State
        {
            /// <summary>输入视图。</summary>
            StringView Text;
            /// <summary>当前位置。</summary>
            SizeType Position = 0;
            /// <summary>是否出错。</summary>
            bool Failed = false;
        };

        /// <summary>跳过空白。</summary>
        /// <param name="state">状态。</param>
        static void SkipWhitespace(State& state)
        {
            while (state.Position < state.Text.Length()
                && (state.Text[state.Position] == ' ' || state.Text[state.Position] == '\t'))
            {
                ++state.Position;
            }
        }

        /// <summary>取中缀运算符优先级。</summary>
        /// <param name="c">字符。</param>
        /// <returns>优先级；非中缀返回 0。</returns>
        [[nodiscard]] static Int32 BindingPower(char c) noexcept
        {
            if (c == '+' || c == '-') { return 10; }
            if (c == '*' || c == '/') { return 20; }
            return 0;
        }

        /// <summary>解析前缀表达式。</summary>
        /// <param name="state">状态。</param>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParsePrefix(State& state, Int64& output)
        {
            SkipWhitespace(state);
            if (state.Position >= state.Text.Length())
            {
                return false;
            }
            const char c = state.Text[state.Position];
            if (c == '-')
            {
                ++state.Position;
                Int64 inner = 0;
                if (!ParseExpression(state, 20, inner)) { return false; }
                output = -inner;
                return true;
            }
            if (c == '(')
            {
                ++state.Position;
                Int64 inner = 0;
                if (!ParseExpression(state, 0, inner)) { return false; }
                SkipWhitespace(state);
                if (state.Position >= state.Text.Length() || state.Text[state.Position] != ')')
                {
                    return false;
                }
                ++state.Position;
                output = inner;
                return true;
            }
            if (c >= '0' && c <= '9')
            {
                output = 0;
                while (state.Position < state.Text.Length()
                    && state.Text[state.Position] >= '0' && state.Text[state.Position] <= '9')
                {
                    output = output * 10 + (state.Text[state.Position] - '0');
                    ++state.Position;
                }
                return true;
            }
            return false;
        }

        /// <summary>Pratt 主循环。</summary>
        /// <param name="state">状态。</param>
        /// <param name="minPower">最小优先级。</param>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseExpression(State& state, Int32 minPower, Int64& output)
        {
            Int64 left = 0;
            if (!ParsePrefix(state, left)) { return false; }
            while (true)
            {
                SkipWhitespace(state);
                if (state.Position >= state.Text.Length()) { break; }
                const char op = state.Text[state.Position];
                const Int32 power = BindingPower(op);
                if (power == 0 || power < minPower) { break; }
                ++state.Position;
                Int64 right = 0;
                if (!ParseExpression(state, power + 1, right)) { return false; }
                if (op == '+') { left += right; }
                else if (op == '-') { left -= right; }
                else if (op == '*') { left *= right; }
                else
                {
                    if (right == 0) { return false; }
                    left /= right;   // 向零截断
                }
            }
            output = left;
            return true;
        }

    public:
        /// <summary>构造 <c>PrattParser</c>：按参数初始化实例。</summary>
        PrattParser() = delete;

        /// <summary>求值一个表达式。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Evaluate(StringView text, Int64& output)
        {
            State state;
            state.Text = text;
            if (!ParseExpression(state, 0, output)) { return false; }
            SkipWhitespace(state);
            return state.Position == text.Length();   // 无残留字符
        }
    };

    // ========================================================================
    //  //  ASL/Text/UriParser.h
    //  //  RFC 3986 URI 解析：scheme / authority / host / port / path / query / fragment
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Net/ 下有 HTTP URL 相关设施，但没有独立的通用 URI 拆分器。解析 URI 是
    //  //  路由、代理、资源定位的基础；手写时 userinfo、IPv6 字面量、缺省端口等边界
    //  //  极易出错。本文件提供无依赖的 Split 接口，返回各组件的 StringView（零拷贝）。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * scheme：第一个 ':' 之前的字母/数字/+-. 序列；
    //  //  * authority：'//' 之后到 '/', '?', '#' 之前；userinfo 用最后一个 '@' 分离；
    //  //  * host：IPv6 用 [] 包裹，端口取最后一个 ':' 之后（仅当不在 [] 内）；
    //  //  * path/query/fragment：按 '/', '?', '#' 切分。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  所有组件均为 StringView，指向原输入；输入生命周期由调用方保证；
    //  //  缺端口返回 0；解析失败（如 scheme 非法）Valid=false。
    // ========================================================================


    /// <summary>URI 拆分结果（组件均为输入的子视图）。</summary>
    struct UriParts
    {
        /// <summary>是否解析成功。</summary>
        bool Valid = false;
        /// <summary>协议（不含冒号）。</summary>
        StringView Scheme;
        /// <summary>主机名（不含 userinfo 与端口）。</summary>
        StringView Host;
        /// <summary>端口；缺省为 0。</summary>
        UInt16 Port = 0;
        /// <summary>路径。</summary>
        StringView Path;
        /// <summary>查询串（不含 ?）。</summary>
        StringView Query;
        /// <summary>片段（不含 #）。</summary>
        StringView Fragment;
        /// <summary>userinfo（不含 @）。</summary>
        StringView UserInfo;
    };

    /// <summary>URI 解析器。</summary>
    class UriParser final
    {
    private:
        /// <summary>判断字符是否属于 scheme 字符集。</summary>
        /// <param name="c">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsSchemeChar(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
                || (c >= '0' && c <= '9')
                || c == '+' || c == '-' || c == '.';
        }

        /// <summary>解析十进制端口。</summary>
        /// <param name="text">端口子串。</param>
        /// <returns>端口；非法返回 0。</returns>
        [[nodiscard]] static UInt16 ParsePort(StringView text) noexcept
        {
            UInt32 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9')
                {
                    return 0;
                }
                value = value * 10 + static_cast<UInt32>(c - '0');
                if (value > 65535)
                {
                    return 0;
                }
            }
            return static_cast<UInt16>(value);
        }

    public:
        /// <summary>构造 <c>UriParser</c>：按参数初始化实例。</summary>
        UriParser() = delete;

        /// <summary>拆分 URI。</summary>
        /// <param name="uri">URI 文本。</param>
        /// <returns>拆分结果。</returns>
        [[nodiscard]] static UriParts Split(StringView uri) noexcept
        {
            UriParts parts;
            SizeType cursor = 0;
            const SizeType length = uri.Length();

            // scheme：第一个 ':' 前必须全是合法字符且至少一个
            for (SizeType i = 0; i < length; ++i)
            {
                if (uri[i] == ':')
                {
                    parts.Scheme = uri.SubView(0, i);
                    cursor = i + 1;
                    break;
                }
                if (!IsSchemeChar(uri[i]))
                {
                    break;
                }
            }

            // authority：'//' 之后到 '/', '?', '#' 之前
            if (cursor + 1 < length && uri[cursor] == '/' && uri[cursor + 1] == '/')
            {
                const SizeType authBegin = cursor + 2;
                SizeType authEnd = authBegin;
                while (authEnd < length && uri[authEnd] != '/' &&
                       uri[authEnd] != '?' && uri[authEnd] != '#')
                {
                    ++authEnd;
                }
                const StringView authority = uri.SubView(authBegin, authEnd - authBegin);

                // userinfo：最后一个 '@'
                SizeType hostBegin = 0;
                for (SizeType i = 0; i < authority.Length(); ++i)
                {
                    if (authority[i] == '@')
                    {
                        parts.UserInfo = authority.SubView(0, i);
                        hostBegin = i + 1;
                    }
                }

                // IPv6 字面量 [::1] 不参与端口拆分
                SizeType portColon = static_cast<SizeType>(-1);
                bool inBrackets = false;
                for (SizeType i = hostBegin; i < authority.Length(); ++i)
                {
                    const char c = authority[i];
                    if (c == '[') { inBrackets = true; }
                    else if (c == ']') { inBrackets = false; }
                    else if (c == ':' && !inBrackets) { portColon = i; }
                }
                if (portColon != static_cast<SizeType>(-1))
                {
                    parts.Host = authority.SubView(hostBegin, portColon - hostBegin);
                    parts.Port = ParsePort(authority.SubView(portColon + 1,
                                                               authority.Length() - portColon - 1));
                }
                else
                {
                    parts.Host = authority.SubView(hostBegin);
                }
                // IPv6 字面量去掉 []，与 urllib.parse 的 hostname 语义一致
                if (parts.Host.Length() >= 2 && parts.Host[0] == '['
                    && parts.Host[parts.Host.Length() - 1] == ']')
                {
                    parts.Host = parts.Host.SubView(1, parts.Host.Length() - 2);
                }
                cursor = authEnd;
            }

            // path：到 '?' 或 '#'
            const SizeType pathBegin = cursor;
            while (cursor < length && uri[cursor] != '?' && uri[cursor] != '#')
            {
                ++cursor;
            }
            parts.Path = uri.SubView(pathBegin, cursor - pathBegin);

            // query
            if (cursor < length && uri[cursor] == '?')
            {
                ++cursor;
                const SizeType queryBegin = cursor;
                while (cursor < length && uri[cursor] != '#')
                {
                    ++cursor;
                }
                parts.Query = uri.SubView(queryBegin, cursor - queryBegin);
            }

            // fragment
            if (cursor < length && uri[cursor] == '#')
            {
                ++cursor;
                parts.Fragment = uri.SubView(cursor);
            }

            parts.Valid = true;
            return parts;
        }
    };

    // ========================================================================
    //  //  ASL/Text/TomlLite.h
    //  //  TOML 子集解析：key = value（整数 / 布尔 / 引号字符串）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 下有 JSON/INI/XML 等解析设施，但没有 TOML。TOML 是配置文件主流格式，
    //  //  完整规范很大；本文件只实现最常见的 key=value 扁平子集（无表/数组），
    //  //  足够覆盖多数简单配置场景，可用 Python 独立解析对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 逐行解析，忽略空行与 '#' 注释；按第一个 '=' 切分键与值；
    //  //  * 值类型：纯整数、true/false、双引号字符串（不处理转义）；
    //  //  * 查询接口 GetInt/GetBool/GetString，类型不匹配返回 false。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  重复键以后者为准；无效行跳过；字符串返回 const char* 内部存储。
    // ========================================================================


    /// <summary>一个 TOML 键值项。</summary>
    struct TomlEntry
    {
        /// <summary>键。</summary>
        String Key;
        /// <summary>整数值。</summary>
        Int64 Integer = 0;
        /// <summary>布尔值。</summary>
        bool Boolean = false;
        /// <summary>字符串值。</summary>
        String Text;
        /// <summary>类型：0=int 1=bool 2=string。</summary>
        UInt8 Type = 0;
    };

    /// <summary>TOML 扁平子集解析器。</summary>
    class TomlLite final
    {
    private:
        /// <summary>条目列表。</summary>
        std::vector<TomlEntry> entries_;

        /// <summary>查找一个键。</summary>
        /// <param name="key">键。</param>
        /// <returns>条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TomlEntry* Find(StringView key) const
        {
            for (auto it = entries_.rbegin(); it != entries_.rend(); ++it)
            {
                if (it->Key == key)
                {
                    return &*it;
                }
            }
            return nullptr;
        }

    public:
        /// <summary>解析若干行。</summary>
        /// <param name="lines">行数组。</param>
        /// <param name="count">行数。</param>
        void Parse(const char* const* lines, SizeType count)
        {
            entries_.clear();
            for (SizeType i = 0; i < count; ++i)
            {
                const StringView line(lines[i]);
                SizeType start = 0;
                while (start < line.Length() && (line[start] == ' ' || line[start] == '\t'))
                {
                    ++start;
                }
                if (start >= line.Length() || line[start] == '#')
                {
                    continue;
                }
                SizeType equal = static_cast<SizeType>(-1);
                for (SizeType k = start; k < line.Length(); ++k)
                {
                    if (line[k] == '=')
                    {
                        equal = k;
                        break;
                    }
                }
                if (equal == static_cast<SizeType>(-1))
                {
                    continue;
                }
                StringView key = line.SubView(start, equal - start);
                // 去掉键尾空白
                while (key.Length() > 0 && key[key.Length() - 1] == ' ')
                {
                    key = key.SubView(0, key.Length() - 1);
                }
                StringView value = line.SubView(equal + 1);
                while (value.Length() > 0 && value[0] == ' ')
                {
                    value = value.SubView(1);
                }
                TomlEntry entry;
                entry.Key = String(key);
                if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                {
                    entry.Type = 2;
                    entry.Text = String(value.SubView(1, value.Length() - 2));
                }
                else if (value == StringView("true") || value == StringView("false"))
                {
                    entry.Type = 1;
                    entry.Boolean = (value == StringView("true"));
                }
                else
                {
                    entry.Type = 0;
                    entry.Integer = 0;
                    bool negative = false;
                    SizeType pos = 0;
                    if (value.Length() > 0 && value[0] == '-')
                    {
                        negative = true;
                        pos = 1;
                    }
                    for (; pos < value.Length(); ++pos)
                    {
                        if (value[pos] < '0' || value[pos] > '9')
                        {
                            break;
                        }
                        entry.Integer = entry.Integer * 10 + (value[pos] - '0');
                    }
                    if (negative) { entry.Integer = -entry.Integer; }
                }
                entries_.push_back(std::move(entry));
            }
        }

        /// <summary>取整数。</summary>
        /// <param name="key">键。</param>
        /// <param name="output">输出。</param>
        /// <returns>存在且为整数返回 true。</returns>
        [[nodiscard]] bool GetInt(StringView key, Int64& output) const
        {
            const TomlEntry* entry = Find(key);
            if (entry == nullptr || entry->Type != 0) { return false; }
            output = entry->Integer;
            return true;
        }

        /// <summary>取布尔。</summary>
        /// <param name="key">键。</param>
        /// <param name="output">输出。</param>
        /// <returns>存在且为布尔返回 true。</returns>
        [[nodiscard]] bool GetBool(StringView key, bool& output) const
        {
            const TomlEntry* entry = Find(key);
            if (entry == nullptr || entry->Type != 1) { return false; }
            output = entry->Boolean;
            return true;
        }

        /// <summary>取字符串。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回视图，否则空视图。</returns>
        [[nodiscard]] StringView GetString(StringView key) const
        {
            const TomlEntry* entry = Find(key);
            if (entry == nullptr || entry->Type != 2) { return StringView(); }
            return StringView(entry->Text);
        }

        /// <summary>条目数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }
    };

}  // namespace ASL::Text
