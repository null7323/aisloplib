#pragma once

// ============================================================================
//  ASL/CodeDom/MarkdownDocEmitter.h
//  Markdown API 文档生成 —— 由模块/类型/字段/方法模型生成 Markdown 文档
//
//  生成内容
//  --------------------------------------------------------------------------
//  * 模块标题与简介；
//  * 按类型输出 <c>### `Name` (Kind)</c>、摘要；
//  * 字段输出为三列表格（Name / Type / Description），单元格内竖线与换行转义；
//  * 方法输出为 <c>##### `Signature`</c>、说明与 Returns 行。
//
//  失败语义
//  --------------------------------------------------------------------------
//  模块名为空、类型缺名/重名、字段缺名/缺类型/重名、方法缺名/重名时返回
//  false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>Markdown 字段条目。</summary>
    struct MarkdownField final
    {
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>字段类型。</summary>
        String Type;
        /// <summary>字段说明。</summary>
        String Description;
    };

    /// <summary>Markdown 方法条目。</summary>
    struct MarkdownMethod final
    {
        /// <summary>方法名（类型内唯一）。</summary>
        String Name;
        /// <summary>完整签名文本；为空时以 Name 代替。</summary>
        String Signature;
        /// <summary>方法说明。</summary>
        String Description;
        /// <summary>返回类型文本；为空则不输出 Returns 行。</summary>
        String Returns;
    };

    /// <summary>Markdown 类型条目。</summary>
    struct MarkdownType final
    {
        /// <summary>类型名。</summary>
        String Name;
        /// <summary>类型种类（class / struct / interface 等）。</summary>
        String Kind = String("class");
        /// <summary>类型摘要。</summary>
        String Summary;
        /// <summary>字段列表。</summary>
        Collections::List<MarkdownField> Fields;
        /// <summary>方法列表。</summary>
        Collections::List<MarkdownMethod> Methods;
    };

    /// <summary>Markdown 模块文档描述。</summary>
    struct MarkdownModule final
    {
        /// <summary>模块名。</summary>
        String Name;
        /// <summary>模块简介。</summary>
        String Summary;
        /// <summary>类型列表。</summary>
        Collections::List<MarkdownType> Types;
    };

    /// <summary>Markdown API 文档生成器。</summary>
    class MarkdownDocEmitter final
    {
    public:
        /// <summary>生成 Markdown 文档文本。</summary>
        /// <param name="module">模块描述。</param>
        /// <param name="output">输出：Markdown 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const MarkdownModule& module, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (module.Name.IsEmpty())
            {
                return Fail(error, "module name must not be empty");
            }
            for (SizeType i = 0; i < module.Types.Count(); ++i)
            {
                const MarkdownType& type = module.Types[i];
                if (type.Name.IsEmpty())
                {
                    return Fail(error, "type missing name");
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (module.Types[j].Name == type.Name)
                    {
                        return Fail(error, "duplicate type: ", type.Name);
                    }
                }
                for (SizeType f = 0; f < type.Fields.Count(); ++f)
                {
                    const MarkdownField& field = type.Fields[f];
                    if (field.Name.IsEmpty())
                    {
                        return Fail(error, "field missing name");
                    }
                    if (field.Type.IsEmpty())
                    {
                        return Fail(error, "field missing type: ", field.Name);
                    }
                    for (SizeType q = 0; q < f; ++q)
                    {
                        if (type.Fields[q].Name == field.Name)
                        {
                            return Fail(error, "duplicate field: ", field.Name);
                        }
                    }
                }
                for (SizeType m = 0; m < type.Methods.Count(); ++m)
                {
                    const MarkdownMethod& method = type.Methods[m];
                    if (method.Name.IsEmpty())
                    {
                        return Fail(error, "method missing name");
                    }
                    for (SizeType q = 0; q < m; ++q)
                    {
                        if (type.Methods[q].Name == method.Name)
                        {
                            return Fail(error, "duplicate method: ", method.Name);
                        }
                    }
                }
            }

            String text("# ");
            text.Append(module.Name);
            text.Append(String("\n\n"));
            if (!module.Summary.IsEmpty())
            {
                text.Append(module.Summary);
                text.Append(String("\n\n"));
            }
            if (!module.Types.IsEmpty())
            {
                text.Append(String("## Types\n\n"));
            }
            for (SizeType i = 0; i < module.Types.Count(); ++i)
            {
                const MarkdownType& type = module.Types[i];
                text.Append(String("### `"));
                text.Append(type.Name);
                text.Append(String("` ("));
                text.Append(type.Kind);
                text.Append(String(")\n\n"));
                if (!type.Summary.IsEmpty())
                {
                    text.Append(type.Summary);
                    text.Append(String("\n\n"));
                }
                if (!type.Fields.IsEmpty())
                {
                    text.Append(String("#### Fields\n\n| Name | Type | Description |\n| --- | --- | --- |\n"));
                    for (SizeType f = 0; f < type.Fields.Count(); ++f)
                    {
                        const MarkdownField& field = type.Fields[f];
                        text.Append(String("| `"));
                        text.Append(EscapeCell(StringView(field.Name)));
                        text.Append(String("` | `"));
                        text.Append(EscapeCell(StringView(field.Type)));
                        text.Append(String("` | "));
                        text.Append(EscapeCell(StringView(field.Description)));
                        text.Append(String(" |\n"));
                    }
                    text.PushBack('\n');
                }
                if (!type.Methods.IsEmpty())
                {
                    text.Append(String("#### Methods\n\n"));
                    for (SizeType m = 0; m < type.Methods.Count(); ++m)
                    {
                        const MarkdownMethod& method = type.Methods[m];
                        text.Append(String("##### `"));
                        text.Append(method.Signature.IsEmpty() ? method.Name : method.Signature);
                        text.Append(String("`\n\n"));
                        if (!method.Description.IsEmpty())
                        {
                            text.Append(method.Description);
                            text.Append(String("\n\n"));
                        }
                        if (!method.Returns.IsEmpty())
                        {
                            text.Append(String("**Returns:** `"));
                            text.Append(method.Returns);
                            text.Append(String("`\n\n"));
                        }
                    }
                }
            }
            if (text.EndsWith(StringView("\n\n")))
            {
                text = String(text.SubView(0, text.Length() - 1));
            }
            output = std::move(text);
            return true;
        }

        /// <summary>转义 Markdown 表格单元格文本（竖线转义、换行替换为空格）。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义后文本。</returns>
        [[nodiscard]] static String EscapeCell(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '|') { output.Append(String("\\|")); }
                else if (ch == '\n' || ch == '\r') { output.PushBack(' '); }
                else { output.PushBack(ch); }
            }
            return output;
        }

    private:
        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">固定消息。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>写入带细节的错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="prefix">消息前缀。</param>
        /// <param name="detail">细节文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* prefix, const String& detail)
        {
            if (error != nullptr)
            {
                String message(prefix);
                message.Append(detail);
                *error = std::move(message);
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom
