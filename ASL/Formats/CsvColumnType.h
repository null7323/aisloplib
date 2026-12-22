// ASL/Formats/CsvColumnType.h
// CSV 列类型推断
#ifndef ASL_FORMATS_CSVCOLUMNTYPE_H
#define ASL_FORMATS_CSVCOLUMNTYPE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>列类型。</summary>
    enum class CsvColumnKind : UInt8
    {
        /// <summary>未知/空。</summary>
        Empty = 0,
        /// <summary>整数。</summary>
        Integer,
        /// <summary>小数。</summary>
        Decimal,
        /// <summary>布尔。</summary>
        Boolean,
        /// <summary>日期（YYYY-MM-DD）。</summary>
        Date,
        /// <summary>文本。</summary>
        Text,
    };

    /// <summary>单列类型推断。</summary>
    class CsvColumnType final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvColumnType() = delete;
        /// <summary>判断单个单元格的值类型。</summary>
        /// <param name="value">单元格文本。</param>
        /// <returns>类型。</returns>
        [[nodiscard]] static CsvColumnKind Classify(StringView value)
        {
            const StringView text = value.Trim();
            if (text.Length() == 0) { return CsvColumnKind::Empty; }
            if (text == StringView("true") || text == StringView("false")
                || text == StringView("TRUE") || text == StringView("FALSE"))
            {
                return CsvColumnKind::Boolean;
            }
            if (LooksLikeDate(text)) { return CsvColumnKind::Date; }
            bool digits = false;
            bool dot = false;
            SizeType index = 0;
            if (text.Data()[0] == '-' || text.Data()[0] == '+') { ++index; }
            for (; index < text.Length(); ++index)
            {
                const char ch = text.Data()[index];
                if (ch >= '0' && ch <= '9')
                {
                    digits = true;
                    continue;
                }
                if (ch == '.' && !dot)
                {
                    dot = true;
                    continue;
                }
                return CsvColumnKind::Text;
            }
            if (!digits) { return CsvColumnKind::Text; }
            return dot ? CsvColumnKind::Decimal : CsvColumnKind::Integer;
        }
        /// <summary>合并两列类型（推断整列）。</summary>
        /// <param name="current">当前列类型。</param>
        /// <param name="value">新单元格。</param>
        /// <returns>合并后的类型。</returns>
        [[nodiscard]] static CsvColumnKind Merge(CsvColumnKind current, StringView value)
        {
            const CsvColumnKind cell = Classify(value);
            if (cell == CsvColumnKind::Empty) { return current; }
            if (current == CsvColumnKind::Empty) { return cell; }
            if (current == cell) { return current; }
            if ((current == CsvColumnKind::Integer && cell == CsvColumnKind::Decimal)
                || (current == CsvColumnKind::Decimal && cell == CsvColumnKind::Integer))
            {
                return CsvColumnKind::Decimal;
            }
            return CsvColumnKind::Text;
        }
        /// <summary>类型名称。</summary>
        /// <param name="kind">类型。</param>
        /// <returns>静态名称。</returns>
        [[nodiscard]] static const char* Name(CsvColumnKind kind) noexcept
        {
            switch (kind)
            {
            case CsvColumnKind::Integer: return "integer";
            case CsvColumnKind::Decimal: return "decimal";
            case CsvColumnKind::Boolean: return "boolean";
            case CsvColumnKind::Date: return "date";
            case CsvColumnKind::Text: return "text";
            default: return "empty";
            }
        }
    private:
        /// <summary>是否形如 YYYY-MM-DD。</summary>
        /// <param name="text">文本。</param>
        /// <returns>是日期返回 true。</returns>
        [[nodiscard]] static bool LooksLikeDate(StringView text) noexcept
        {
            if (text.Length() != 10) { return false; }
            for (SizeType index = 0; index < 10; ++index)
            {
                const char ch = text.Data()[index];
                if (index == 4 || index == 7)
                {
                    if (ch != '-') { return false; }
                    continue;
                }
                if (ch < '0' || ch > '9') { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_CSVCOLUMNTYPE_H
