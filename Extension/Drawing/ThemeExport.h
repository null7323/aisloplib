#pragma once

// ============================================================================
//  Extension/ThemeExport.h
//  把 AccessiblePalette 导出为 CSS 变量 / CSS 规则 / JSON
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    AccessiblePalette 只算出一组颜色，前端 / 设计工具需要的是能直接粘进
//    样式表的变量。手写导出容易错在：变量名大小写风格不统一（JSON 用
//    camelCase、CSS 用 kebab-case）、忘记加 `--` 前缀、以及把深色模式与浅色
//    模式导出成同一套变量导致互相覆盖。
//
//  约定
//  --------------------------------------------------------------------------
//    * CSS 变量名统一为 kebab-case，默认前缀 --color，可按需替换；
//    * 每条声明以分号结尾、独占一行，顺序固定，便于 diff；
//    * ToCssRule 默认选择器 :root，深色模式由调用方自行包裹媒体查询；
//    * JSON 字段使用 camelCase，数值统一输出大写 Hex，布尔字段为 isDark。
//
//  命名空间按功能命名为 ASL::Drawing，不带 Extension 层。
// ============================================================================

#include "AccessiblePalette.h"
#include "ColorSpaces.h"

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <string>

namespace ASL::Drawing
{
    /// <summary>配色主题导出。</summary>
    class ThemeExport final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>导出一条 CSS 变量声明。</summary>
        /// <param name="output">输出。</param>
        /// <param name="prefix">变量前缀。</param>
        /// <param name="name">kebab-case 名称。</param>
        /// <param name="color">颜色。</param>
        static void AppendVariable(std::string& output, const std::string& prefix,
                                   const char* name, const Color& color)
        {
            output += prefix;
            output += '-';
            output += name;
            output += ": ";
            const String hex = ColorSpaces::ToHex(color);
            output.append(hex.Data(), hex.Length());
            output += ";\n";
        }

    public:
        /// <summary>导出为 CSS 变量声明列表。</summary>
        /// <param name="palette">配色。</param>
        /// <param name="prefix">变量前缀，默认 --color。</param>
        /// <returns>每行一条声明。</returns>
        [[nodiscard]] static String ToCssVariables(
            const AccessiblePalette& palette,
            const String& prefix = String("--color"))
        {
            const std::string head = ToStd(prefix);
            std::string output;
            AppendVariable(output, head, "brand", palette.Brand);
            AppendVariable(output, head, "on-brand", palette.OnBrand);
            AppendVariable(output, head, "surface", palette.Surface);
            AppendVariable(output, head, "on-surface", palette.OnSurface);
            AppendVariable(output, head, "border", palette.Border);
            AppendVariable(output, head, "hover", palette.Hover);
            AppendVariable(output, head, "active", palette.Active);
            AppendVariable(output, head, "disabled", palette.Disabled);
            AppendVariable(output, head, "on-disabled", palette.OnDisabled);
            return MakeString(output);
        }

        /// <summary>导出为一条 CSS 规则。</summary>
        /// <param name="palette">配色。</param>
        /// <param name="selector">选择器，默认 :root。</param>
        /// <param name="prefix">变量前缀。</param>
        /// <returns>CSS 规则文本。</returns>
        [[nodiscard]] static String ToCssRule(
            const AccessiblePalette& palette,
            const String& selector = String(":root"),
            const String& prefix = String("--color"))
        {
            std::string output = ToStd(selector);
            output += " {\n";
            const String variables = ToCssVariables(palette, prefix);
            std::string indented;
            indented.reserve(variables.Length() + 16);
            for (SizeType i = 0; i < variables.Length(); ++i)
            {
                indented += ' ';
                indented += ' ';
                while (i < variables.Length() && variables[i] != '\n')
                {
                    indented += variables[i];
                    ++i;
                }
                indented += '\n';
            }
            output += indented;
            output += "}\n";
            return MakeString(output);
        }

        /// <summary>导出为 JSON（camelCase 字段）。</summary>
        /// <param name="palette">配色。</param>
        /// <param name="pretty">是否缩进。</param>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] static String ToJson(const AccessiblePalette& palette,
                                           bool pretty = true)
        {
            const char* newline = pretty ? "\n" : "";
            const char* indent = pretty ? "  " : "";
            std::string output = "{";
            output += newline;
            auto field = [&output, indent, newline](const char* name, const Color& color,
                                                    bool last)
            {
                output += indent;
                output += '"';
                output += name;
                output += "\": \"";
                const String hex = ColorSpaces::ToHex(color);
                output.append(hex.Data(), hex.Length());
                output += '"';
                if (!last) { output += ','; }
                output += newline;
            };
            field("brand", palette.Brand, false);
            field("onBrand", palette.OnBrand, false);
            field("surface", palette.Surface, false);
            field("onSurface", palette.OnSurface, false);
            field("border", palette.Border, false);
            field("hover", palette.Hover, false);
            field("active", palette.Active, false);
            field("disabled", palette.Disabled, false);
            field("onDisabled", palette.OnDisabled, false);
            output += indent;
            output += "\"isDark\": ";
            output += palette.IsDark ? "true" : "false";
            output += newline;
            output += '}';
            return MakeString(output);
        }
    };
}  // namespace ASL::Drawing
