// ASL/Formats/MesonBuildOption.h
// Meson 构建选项 meson_options.txt
#ifndef ASL_FORMATS_MESONBUILDOPTION_H
#define ASL_FORMATS_MESONBUILDOPTION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>首个 Meson 选项的字段。</summary>
    struct MesonOptionFields
    {
        /// <summary>选项名称。</summary>
        String Name;
        /// <summary>选项类型，如 boolean、combo、string。</summary>
        String Type;
        /// <summary>默认值文本，如 true、debug。</summary>
        String Value;
        /// <summary>文件里的选项总数。</summary>
        SizeType OptionCount = 0;
    };

    /// <summary>meson_options.txt 解析器：按括号配对切出 option(...) 调用再读取字段。</summary>
    class MesonBuildOption final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MesonBuildOption() = delete;
        /// <summary>解析 meson_options.txt 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>至少解析到一个含名称与类型的选项时返回 true。</returns>
        static bool Parse(StringView text, MesonOptionFields& fields)
        {
            MesonOptionFields result;
            SizeType cursor = 0;
            while ((cursor = text.IndexOf(StringView("option("), cursor)) != StringView::NPos)
            {
                ++result.OptionCount;
                cursor += 7;
            }
            if (result.OptionCount == 0) { return false; }
            const SizeType head = text.IndexOf(StringView("option("));
            const SizeType end = FindBlockEnd(text, head);
            const StringView block = text.SubString(head, end - head);
            result.Name = String(ValueAfter(block, StringView("option(")));
            result.Type = String(ValueAfter(block, StringView("type:")));
            result.Value = String(ValueAfter(block, StringView("value:")));
            if (result.Name.IsEmpty() || result.Type.IsEmpty()) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断首个选项是否为布尔类型。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>类型为 boolean 时返回 true。</returns>
        [[nodiscard]] static bool IsBoolean(const MesonOptionFields& fields) noexcept
        {
            return fields.Type == "boolean";
        }
    private:
        /// <summary>找到与起始左括号配对的右括号；未闭合时返回文本长度。</summary>
        static SizeType FindBlockEnd(StringView text, SizeType start) noexcept
        {
            Int32 depth = 0;
            for (SizeType index = start; index < text.Length(); ++index)
            {
                if (text[index] == '(') { ++depth; }
                else if (text[index] == ')') { --depth; if (depth == 0) { return index; } }
            }
            return text.Length();
        }
        /// <summary>读取关键字之后的值（引号内文本或裸值）。</summary>
        static StringView ValueAfter(StringView block, StringView key) noexcept
        {
            const SizeType head = block.IndexOf(key);
            if (head == StringView::NPos) { return StringView(); }
            SizeType index = head + key.Length();
            while (index < block.Length() && (block[index] == ' ' || block[index] == '\t')) { ++index; }
            if (index >= block.Length()) { return StringView(); }
            if (block[index] == '\'')
            {
                const SizeType end = block.IndexOf('\'', index + 1);
                if (end == StringView::NPos) { return StringView(); }
                return block.SubString(index + 1, end - index - 1);
            }
            SizeType end = index;
            while (end < block.Length() && block[end] != ',' && block[end] != ')' &&
                   block[end] != ' ' && block[end] != '\t' && block[end] != '\n')
            {
                ++end;
            }
            return block.SubString(index, end - index);
        }
    };
}
#endif  // ASL_FORMATS_MESONBUILDOPTION_H
