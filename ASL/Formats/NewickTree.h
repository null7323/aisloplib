// ASL/Formats/NewickTree.h
// Newick 树形文本的叶节点与深度统计
#ifndef ASL_FORMATS_NEWICKTREE_H
#define ASL_FORMATS_NEWICKTREE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Newick 树统计字段。</summary>
    struct NewickTreeInfo
    {
        /// <summary>叶节点数。</summary>
        SizeType LeafCount = 0;
        /// <summary>最大嵌套深度，即括号层数峰值。</summary>
        SizeType Depth = 0;
        /// <summary>是否带枝长，即出现过冒号。</summary>
        bool HasBranchLength = false;
    };

    /// <summary>Newick 树解析器。</summary>
    /// <remarks>
    /// 左括号加深一层并刷新峰值，右括号退一层；逗号、右括号与冒号都会
    /// 结束当前名称片段。名称在冒号前结束的算叶节点，冒号之后的数字是
    /// 枝长，不重复计数。
    /// </remarks>
    class NewickTree final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NewickTree() = delete;
        /// <summary>统计叶节点与深度。</summary>
        /// <param name="text">Newick 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>叶节点数。</returns>
        static SizeType Parse(StringView text, NewickTreeInfo& info)
        {
            NewickTreeInfo result;
            SizeType level = 0;
            String token;
            bool inBranch = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch == '(')
                {
                    ++level;
                    if (level > result.Depth) { result.Depth = level; }
                    continue;
                }
                if (ch == ',' || ch == ')')
                {
                    if (!inBranch && !token.IsEmpty()) { ++result.LeafCount; }
                    token.Clear();
                    inBranch = false;
                    if (ch == ')' && level > 0) { --level; }
                    continue;
                }
                if (ch == ':')
                {
                    if (!token.IsEmpty()) { ++result.LeafCount; }
                    result.HasBranchLength = true;
                    token.Clear();
                    inBranch = true;
                    continue;
                }
                if (ch == ';' || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { continue; }
                token.PushBack(ch);
            }
            if (!inBranch && !token.IsEmpty()) { ++result.LeafCount; }
            info = std::move(result);
            return info.LeafCount;
        }
        /// <summary>检查括号是否配对。</summary>
        /// <param name="text">Newick 文本。</param>
        /// <returns>配对且不出现多余右括号时返回 true。</returns>
        [[nodiscard]] static bool IsBalanced(StringView text) noexcept
        {
            SizeType level = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] == '(')
                {
                    ++level;
                }
                else if (text[index] == ')')
                {
                    if (level == 0) { return false; }
                    --level;
                }
            }
            return level == 0;
        }
    };
}
#endif  // ASL_FORMATS_NEWICKTREE_H
