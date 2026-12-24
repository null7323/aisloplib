// ASL/Formats/Icd10Code.h
// ICD-10 疾病分类编码的校验与规范化
#ifndef ASL_FORMATS_ICD10CODE_H
#define ASL_FORMATS_ICD10CODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ICD-10 编码拆解结果。</summary>
    struct Icd10Fields
    {
        /// <summary>规范化后的编码（不含小数点）。</summary>
        String Code;
        /// <summary>章字母（首位，如 A 表示传染病章）。</summary>
        String Chapter;
        /// <summary>类目（第 2 至第 3 位的两位数字）。</summary>
        String Category;
        /// <summary>亚目（小数点之后的 1 至 4 位）。</summary>
        String Subcategory;
        /// <summary>是否带小数点书写。</summary>
        bool HasDot = false;
    };

    /// <summary>ICD-10 编码解析器。</summary>
    /// <remarks>
    /// ICD-10 编码形如 A00 到 Z99，可再带一个小数点和 1 至 4 位亚目，
    /// 例如 I10、E11.9、S72.001。临床系统里也常见省略小数点的写法
    /// （E119），因此 Normalize 会把小数点去掉后再比较。
    /// </remarks>
    class Icd10Code final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Icd10Code() = delete;
        /// <summary>解析编码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>编码合法时返回 true。</returns>
        static bool Parse(StringView code, Icd10Fields& fields)
        {
            if (!Validate(code)) { return false; }
            Icd10Fields result;
            result.Code = Normalize(code);
            result.Chapter = String(code.SubString(0, 1));
            result.Category = String(code.SubString(1, 2));
            if (code.Length() > 3)
            {
                result.HasDot = code.Data()[3] == '.';
                result.Subcategory = result.Code.SubString(3);
            }
            fields = std::move(result);
            return true;
        }
        /// <summary>校验编码结构。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>章字母 + 两位数字 + 可选小数点 + 至多 4 位亚目时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() < 3 || code.Length() > 8) { return false; }
            const char* text = code.Data();
            if (text[0] < 'A' || text[0] > 'Z') { return false; }
            if (text[1] < '0' || text[1] > '9') { return false; }
            if (text[2] < '0' || text[2] > '9') { return false; }
            SizeType index = 3;
            if (index < code.Length() && text[index] == '.') { ++index; }
            const SizeType tail = code.Length() - index;
            if (tail > 4) { return false; }
            for (; index < code.Length(); ++index)
            {
                if (!IsUpperAlnum(text[index])) { return false; }
            }
            return true;
        }
        /// <summary>去掉小数点后的规范形式。</summary>
        /// <param name="code">原始文本。</param>
        /// <returns>不含小数点的编码；入参非法时原样返回。</returns>
        [[nodiscard]] static String Normalize(StringView code)
        {
            String result;
            const SizeType codeLength = code.Length();
            for (SizeType index = 0; index < codeLength; ++index)
            {
                const char ch = code.Data()[index];
                if (ch == '.') { continue; }
                result.PushBack(ch);
            }
            return result;
        }
    private:
        /// <summary>判断是否为大写字母或数字。</summary>
        /// <param name="value">字符。</param>
        /// <returns>属于 0 至 9 或 A 至 Z 返回 true。</returns>
        static bool IsUpperAlnum(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return true; }
            return value >= 'A' && value <= 'Z';
        }
    };
}
#endif  // ASL_FORMATS_ICD10CODE_H
