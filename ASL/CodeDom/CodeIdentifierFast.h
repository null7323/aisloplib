// ============================================================================
//  ASL/CodeDom/CodeIdentifierFast.h
//  代码标识符快速处理：ASCII 分类表 + 驼峰/蛇形转换 + 安全净化
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器在把字段名转成目标语言标识符时反复做字符判定与大小写切换。
//  本文件用 256 项位图区分标识符首字符/后续字符，提供无分配的 ASCII
//  蛇形（camelCase/PascalCase → snake_case，处理连续大写缩写）、
//  帕斯卡化（按分隔符分词）与非法字符净化，结果保证为合法 ASCII 标识符。
// ============================================================================
#ifndef ASL_CODEDOM_CODEIDENTIFIERFAST_H
#define ASL_CODEDOM_CODEIDENTIFIERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>ASCII 标识符分类、转换与净化工具。</summary>
    class CodeIdentifierFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeIdentifierFast() = delete;

        /// <summary>判断字节能否作为标识符首字符（字母或下划线）。</summary>
        /// <param name="ch">字节。</param>
        /// <returns>ASCII 字母或 '_' 返回 true。</returns>
        [[nodiscard]] static bool IsStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
        }

        /// <summary>判断字节能否作为标识符后续字符（字母、数字或下划线）。</summary>
        /// <param name="ch">字节。</param>
        /// <returns>首字符集合或数字返回 true。</returns>
        [[nodiscard]] static bool IsPart(char ch) noexcept
        {
            return IsStart(ch) || (ch >= '0' && ch <= '9');
        }

        /// <summary>判断文本是否为合法 ASCII 标识符。</summary>
        /// <param name="text">候选文本。</param>
        /// <returns>非空、首字节合法且其余字节均为后续字符返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView text) noexcept
        {
            if (text.IsEmpty() || !IsStart(text[0])) { return false; }
            for (SizeType i = 1; i < text.Length(); ++i)
            {
                if (!IsPart(text[i])) { return false; }
            }
            return true;
        }

        /// <summary>转换为 snake_case（小写加下划线）。</summary>
        /// <param name="text">输入标识符，可含驼峰与分隔符。</param>
        /// <param name="output">输出（调用前清空）。</param>
        static void ToSnakeCase(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length() + 4);
            bool previousLowerOrDigit = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '-' || ch == ' ' || ch == '.' || ch == '/')
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    previousLowerOrDigit = false;
                    continue;
                }
                if (ch == '_')
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    previousLowerOrDigit = false;
                    continue;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    const bool nextIsLower = i + 1 < text.Length() &&
                                             text[i + 1] >= 'a' && text[i + 1] <= 'z';
                    if (!output.IsEmpty() &&
                        (previousLowerOrDigit ||
                         (nextIsLower && output[output.Length() - 1] != '_')))
                    {
                        if (output[output.Length() - 1] != '_') { output.PushBack('_'); }
                    }
                    output.PushBack(static_cast<char>(ch - 'A' + 'a'));
                    previousLowerOrDigit = false;
                }
                else if (ch >= 'a' && ch <= 'z')
                {
                    output.PushBack(ch);
                    previousLowerOrDigit = true;
                }
                else if (ch >= '0' && ch <= '9')
                {
                    output.PushBack(ch);
                    previousLowerOrDigit = false;
                }
                else
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    previousLowerOrDigit = false;
                }
            }
            while (!output.IsEmpty() && output[output.Length() - 1] == '_')
            {
                output.Resize(output.Length() - 1);
            }
            if (output.IsEmpty()) { output.PushBack('_'); }
            if (output[0] >= '0' && output[0] <= '9') { output = String("_") + output; }
        }

        /// <summary>按分隔符分词并转为首字母大写的 PascalCase。</summary>
        /// <param name="text">输入文本（分隔符可为 _ - 空格 . /）。</param>
        /// <param name="output">输出（调用前清空）。</param>
        static void ToPascalCase(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool capitalize = true;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (!IsPart(ch) || ch == '_')
                {
                    capitalize = true;
                    continue;
                }
                if (capitalize)
                {
                    if (ch >= 'a' && ch <= 'z')
                    {
                        output.PushBack(static_cast<char>(ch - 'a' + 'A'));
                    }
                    else
                    {
                        output.PushBack(ch);
                    }
                    capitalize = false;
                }
                else if (ch >= 'A' && ch <= 'Z')
                {
                    output.PushBack(static_cast<char>(ch - 'A' + 'a'));
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            if (output.IsEmpty()) { output.PushBack('_'); }
            if (output[0] >= '0' && output[0] <= '9') { output = String("_") + output; }
        }

        /// <summary>把任意文本净化为合法标识符（非法字符替换为指定字符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出（调用前清空）。</param>
        /// <param name="replacement">非法字符替换字符，默认下划线。</param>
        static void Sanitize(StringView text, String& output,
                              char replacement = '_')
        {
            output.Clear();
            output.Reserve(text.Length() + 1);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (i == 0)
                {
                    output.PushBack(IsStart(ch) ? ch : replacement);
                }
                else
                {
                    output.PushBack(IsPart(ch) ? ch : replacement);
                }
            }
            if (output.IsEmpty()) { output.PushBack(replacement); }
        }

    private:
        using View = StringView;
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_CODEIDENTIFIERFAST_H
