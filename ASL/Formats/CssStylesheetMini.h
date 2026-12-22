// ASL/Formats/CssStylesheetMini.h
// 极简 CSS 规则扫描
#ifndef ASL_FORMATS_CSSSTYLESHEETMINI_H
#define ASL_FORMATS_CSSSTYLESHEETMINI_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 CSS 规则。</summary>
    struct CssRule
    {
        /// <summary>选择器文本（已去空白）。</summary>
        String Selector;
        /// <summary>声明条数（以分号计）。</summary>
        SizeType DeclarationCount = 0;
    };

    /// <summary>样式表摘要。</summary>
    struct CssStylesheet
    {
        /// <summary>规则列表。</summary>
        Collections::List<CssRule> Rules;
    };

    /// <summary>极简 CSS 规则扫描器。</summary>
    /// <remarks>
    /// 只识别"选择器 { 声明 }"这一层结构，跳过注释与 @ 规则的内容，
    /// 足以统计规则条数、声明条数并按选择器查找，不构建完整的 CSS 语法树。
    /// </remarks>
    class CssStylesheetMini final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CssStylesheetMini() = delete;
        /// <summary>扫描样式表。</summary>
        /// <param name="text">CSS 文本。</param>
        /// <param name="sheet">输出摘要。</param>
        /// <returns>解析出的规则条数。</returns>
        static SizeType Parse(StringView text, CssStylesheet& sheet)
        {
            CssStylesheet result;
            SizeType index = 0;
            SizeType blockStart = 0;
            bool insideBlock = false;
            const SizeType length = text.Length();
            for (SizeType cursor = 0; cursor < length; ++cursor)
            {
                const char value = text.Data()[cursor];
                if (!insideBlock && value == '/' && cursor + 1 < length &&
                    text.Data()[cursor + 1] == '*')
                {
                    cursor += 2;
                    while (cursor + 1 < length &&
                           !(text.Data()[cursor] == '*' && text.Data()[cursor + 1] == '/'))
                    {
                        ++cursor;
                    }
                    blockStart = cursor + 2;
                    continue;
                }
                if (value == '{')
                {
                    insideBlock = true;
                    index = cursor + 1;
                    continue;
                }
                if (value == '}' && insideBlock)
                {
                    CssRule rule;
                    rule.Selector = String(text.SubString(blockStart, index - blockStart - 1).Trim());
                    for (SizeType item = index; item < cursor; ++item)
                    {
                        rule.DeclarationCount += text.Data()[item] == ';' ? 1u : 0u;
                    }
                    result.Rules.PushBack(std::move(rule));
                    insideBlock = false;
                    blockStart = cursor + 1;
                }
            }
            sheet = std::move(result);
            return sheet.Rules.Count();
        }
        /// <summary>按选择器查找规则。</summary>
        /// <param name="sheet">样式表摘要。</param>
        /// <param name="selector">选择器文本。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const CssRule* FindRule(const CssStylesheet& sheet,
                                                     StringView selector)
        {
            for (SizeType index = 0; index < sheet.Rules.Count(); ++index)
            {
                if (sheet.Rules[index].Selector == String(selector))
                {
                    return &sheet.Rules[index];
                }
            }
            return nullptr;
        }
    };
}
#endif  // ASL_FORMATS_CSSSTYLESHEETMINI_H
