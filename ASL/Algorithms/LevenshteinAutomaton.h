// ============================================================================
//  ASL/Algorithms/LevenshteinAutomaton.h
//   Levenshtein 自动机：在 O(n·k) 时间内判定候选文本与模式的编辑距离是否 <= k，
//  支持「整串匹配」「子串近似包含」与「枚举邻域内全部字符串」。
//
//    * 状态 = (已匹配模式长度 i, 已用编辑数 e)，按位图存储并做 ε 闭包
//      （删除一个模式字符 = 沿 i 前进但吃掉 0 个文本字符）；
//    * 与 Text::StringSimilarity::Levenshtein 的区别：本类面向**增量扫描**
//      与**邻域枚举**，不对每个候选做完整 DP 表。
// ============================================================================
#ifndef ASL_ALGORITHMS_LEVENSHTEINAUTOMATON_H
#define ASL_ALGORITHMS_LEVENSHTEINAUTOMATON_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>Levenshtein 自动机（编辑距离阈值匹配器）。</summary>
    class LevenshteinAutomaton
    {
    public:
        /// <summary>构造自动机。</summary>
        /// <param name="pattern">模式串。</param>
        /// <param name="maxDistance">最大编辑距离（负值按 0 处理）。</param>
        explicit LevenshteinAutomaton(StringView pattern, Int32 maxDistance = 1)
        {
            pattern_.Append(pattern);
            patternLength_ = static_cast<Int32>(pattern_.Length());
            maxDistance_ = maxDistance < 0 ? 0 : maxDistance;
            BuildStartStates();
        }

        /// <summary>模式串。</summary>
        /// <returns>模式引用。</returns>
        [[nodiscard]] const String& Pattern() const noexcept { return pattern_; }

        /// <summary>最大编辑距离。</summary>
        /// <returns>阈值 k。</returns>
        [[nodiscard]] Int32 MaxDistance() const noexcept { return maxDistance_; }

        /// <summary>整串匹配时的编辑距离。</summary>
        /// <param name="text">候选文本。</param>
        /// <returns>距离（0..k）；超过阈值返回 -1。</returns>
        [[nodiscard]] Int32 MatchDistance(StringView text) const
        {
            std::vector<char> states = startStates_;
            std::vector<char> next;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                Step(states, text.Data()[index], next);
                states.swap(next);
            }
            return MinAcceptDistance(states);
        }

        /// <summary>判断整串是否在编辑距离阈值内。</summary>
        /// <param name="text">候选文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] bool Matches(StringView text) const
        {
            return MatchDistance(text) >= 0;
        }

        /// <summary>判断文本的某个子串是否在编辑距离阈值内（近似包含）。</summary>
        /// <param name="text">候选文本。</param>
        /// <returns>存在近似子串返回 true。</returns>
        [[nodiscard]] bool ContainsApprox(StringView text) const
        {
            std::vector<char> states = startStates_;
            if (MinAcceptDistance(states) >= 0) { return true; }
            std::vector<char> next;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                Step(states, text.Data()[index], next);
                // 允许在任意位置重新开始匹配（近似子串）
                for (SizeType state = 0; state < next.size(); ++state)
                {
                    if (startStates_[state] != 0) { next[state] = 1; }
                }
                ApplyClosure(next);
                states.swap(next);
                if (MinAcceptDistance(states) >= 0) { return true; }
            }
            return false;
        }

        /// <summary>枚举全部在阈值内的字符串（字母表取模式中的不同字符）。</summary>
        /// <param name="maxResults">最多返回的条数（&lt;= 0 返回空）。</param>
        /// <returns>结果列表（含空串，若模式长度 &lt;= k）。</returns>
        [[nodiscard]] Collections::List<String> Enumerate(Int32 maxResults) const
        {
            Collections::List<String> results;
            if (maxResults <= 0) { return results; }
            if (MinAcceptDistance(startStates_) >= 0) { results.PushBack(String()); }
            if (pattern_.IsEmpty()) { return results; }
            String alphabet;
            const SizeType pattern_Length = pattern_.Length();
            for (SizeType index = 0; index < pattern_Length; ++index)
            {
                const char c = pattern_.Data()[index];
                bool exists = false;
                for (SizeType k = 0; k < alphabet.Length(); ++k)
                {
                    if (alphabet.Data()[k] == c) { exists = true; break; }
                }
                if (!exists) { alphabet.PushBack(c); }
            }
            EnumerateRecursive(startStates_, String(), alphabet, maxResults, results);
            return results;
        }

    private:
        /// <summary>状态位图长度（(m+1)*(k+1)）。</summary>
        /// <returns>状态数。</returns>
        [[nodiscard]] SizeType StateCount() const noexcept
        {
            return static_cast<SizeType>((patternLength_ + 1) * (maxDistance_ + 1));
        }

        /// <summary>状态下标。</summary>
        /// <param name="matched">已匹配的模式字符数。</param>
        /// <param name="edits">已用编辑数。</param>
        /// <returns>位图下标。</returns>
        [[nodiscard]] SizeType Index(Int32 matched, Int32 edits) const noexcept
        {
            return static_cast<SizeType>(matched * (maxDistance_ + 1) + edits);
        }

        /// <summary>构建初始状态（(0,0) 的 ε 闭包 = 全部 (i,i)）。</summary>
        void BuildStartStates()
        {
            startStates_.assign(StateCount(), 0);
            startStates_[Index(0, 0)] = 1;
            ApplyClosure(startStates_);
        }

        /// <summary>ε 闭包：删除模式字符不消耗文本字符，沿 i 递增一次即可传播完。</summary>
        /// <param name="states">状态位图（就地修改）。</param>
        void ApplyClosure(std::vector<char>& states) const
        {
            for (Int32 matched = 0; matched < patternLength_; ++matched)
            {
                for (Int32 edits = 0; edits < maxDistance_; ++edits)
                {
                    if (states[Index(matched, edits)] == 0) { continue; }
                    states[Index(matched + 1, edits + 1)] = 1;
                }
            }
        }

        /// <summary>读入一个文本字符并推进状态集。</summary>
        /// <param name="current">当前状态位图。</param>
        /// <param name="c">文本字符。</param>
        /// <param name="next">输出状态位图（先清空）。</param>
        void Step(const std::vector<char>& current, char c, std::vector<char>& next) const
        {
            next.assign(StateCount(), 0);
            for (Int32 matched = 0; matched <= patternLength_; ++matched)
            {
                for (Int32 edits = 0; edits <= maxDistance_; ++edits)
                {
                    if (current[Index(matched, edits)] == 0) { continue; }
                    if (edits < maxDistance_)
                    {
                        // 插入：文本多一个字符，模式不前进
                        next[Index(matched, edits + 1)] = 1;
                    }
                    if (matched < patternLength_)
                    {
                        if (pattern_.Data()[matched] == c)
                        {
                            next[Index(matched + 1, edits)] = 1;
                        }
                        if (edits < maxDistance_)
                        {
                            // 替换
                            next[Index(matched + 1, edits + 1)] = 1;
                        }
                    }
                }
            }
            ApplyClosure(next);
        }

        /// <summary>状态集中达成整串匹配的最小编辑数。</summary>
        /// <param name="states">状态位图。</param>
        /// <returns>最小编辑数；无接受状态返回 -1。</returns>
        [[nodiscard]] Int32 MinAcceptDistance(const std::vector<char>& states) const
        {
            for (Int32 edits = 0; edits <= maxDistance_; ++edits)
            {
                if (states[Index(patternLength_, edits)] != 0) { return edits; }
            }
            return -1;
        }

        /// <summary>DFS 枚举接受串（按字母表逐字符扩展）。</summary>
        /// <param name="states">当前状态集。</param>
        /// <param name="buffer">已生成前缀。</param>
        /// <param name="alphabet">字母表。</param>
        /// <param name="maxResults">结果上限。</param>
        /// <param name="results">输出结果。</param>
        void EnumerateRecursive(const std::vector<char>& states, const String& buffer,
                                const String& alphabet, Int32 maxResults,
                                Collections::List<String>& results) const
        {
            if (static_cast<Int32>(results.Count()) >= maxResults) { return; }
            if (static_cast<Int32>(buffer.Length()) >= patternLength_ + maxDistance_)
            {
                return;
            }
            std::vector<char> next;
            const SizeType alphabetLength = alphabet.Length();
            for (SizeType index = 0; index < alphabetLength; ++index)
            {
                if (static_cast<Int32>(results.Count()) >= maxResults) { return; }
                Step(states, alphabet.Data()[index], next);
                String extended = buffer;
                extended.PushBack(alphabet.Data()[index]);
                if (MinAcceptDistance(next) >= 0) { results.PushBack(extended); }
                EnumerateRecursive(next, extended, alphabet, maxResults, results);
            }
        }

        /// <summary>模式串。</summary>
        String pattern_;
        /// <summary>模式长度。</summary>
        Int32 patternLength_ = 0;
        /// <summary>最大编辑距离。</summary>
        Int32 maxDistance_ = 0;
        /// <summary>起始状态集（(0,0) 的 ε 闭包）。</summary>
        std::vector<char> startStates_;
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_LEVENSHTEINAUTOMATON_H
