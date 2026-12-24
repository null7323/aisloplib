// ASL/Formats/BazelWorkspace.h
// Bazel WORKSPACE 仓库规则
#ifndef ASL_FORMATS_BAZELWORKSPACE_H
#define ASL_FORMATS_BAZELWORKSPACE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WORKSPACE 仓库规则摘要。</summary>
    struct BazelWorkspaceFields
    {
        /// <summary>仓库规则总数（http_archive 与 git_repository 之和）。</summary>
        SizeType RuleCount = 0;
        /// <summary>http_archive 规则数。</summary>
        SizeType HttpArchiveCount = 0;
        /// <summary>git_repository 规则数。</summary>
        SizeType GitRepositoryCount = 0;
        /// <summary>首个规则的名称。</summary>
        String FirstName;
    };

    /// <summary>Bazel WORKSPACE 解析器：按括号配对切出规则调用再读取 name 字段。</summary>
    class BazelWorkspace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BazelWorkspace() = delete;
        /// <summary>解析 WORKSPACE 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>至少有一条仓库规则时返回 true。</returns>
        static bool Parse(StringView text, BazelWorkspaceFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            BazelWorkspaceFields result;
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                const SizeType http = text.IndexOf(StringView("http_archive("), cursor);
                const SizeType git = text.IndexOf(StringView("git_repository("), cursor);
                if (http == StringView::NPos && git == StringView::NPos) { break; }
                const bool isHttp = git == StringView::NPos || (http != StringView::NPos && http < git);
                const SizeType head = isHttp ? http : git;
                if (isHttp) { ++result.HttpArchiveCount; }
                else { ++result.GitRepositoryCount; }
                const SizeType close = FindCallEnd(text, head);
                const SizeType end = (close == StringView::NPos) ? text.Length() : close + 1;
                if (result.RuleCount == 0)
                {
                    result.FirstName = String(ReadField(text.SubString(head, end - head), StringView("name")));
                }
                ++result.RuleCount;
                cursor = end;
            }
            fields = std::move(result);
            return fields.RuleCount > 0;
        }
        /// <summary>判断是否加载了 git 依赖。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>git_repository 规则数非零时返回 true。</returns>
        [[nodiscard]] static bool HasGitRepository(const BazelWorkspaceFields& fields) noexcept
        {
            return fields.GitRepositoryCount > 0;
        }
    private:
        /// <summary>找到与起始左括号配对的右括号。</summary>
        static SizeType FindCallEnd(StringView text, SizeType start) noexcept
        {
            Int32 depth = 0;
            for (SizeType index = start; index < text.Length(); ++index)
            {
                if (text[index] == '(') { ++depth; }
                else if (text[index] == ')') { --depth; if (depth == 0) { return index; } }
            }
            return StringView::NPos;
        }
        /// <summary>读取 name = "..." 形式字段的值。</summary>
        static String ReadField(StringView block, StringView key)
        {
            const SizeType head = block.IndexOf(key);
            if (head == StringView::NPos) { return String(); }
            SizeType index = head + key.Length();
            while (index < block.Length() && block[index] != '=') { ++index; }
            if (index >= block.Length()) { return String(); }
            while (index < block.Length() && block[index] != '"') { ++index; }
            if (index >= block.Length()) { return String(); }
            const SizeType end = block.IndexOf('"', index + 1);
            if (end == StringView::NPos) { return String(); }
            return String(block.SubString(index + 1, end - index - 1));
        }
    };
}
#endif  // ASL_FORMATS_BAZELWORKSPACE_H
