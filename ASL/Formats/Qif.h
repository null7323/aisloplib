// ============================================================================
//  ASL/Formats/Qif.h
//  QIF（Quicken Interchange Format）账目读写。
//
//    * 文件以 "!Type:Bank" 之类的类型行开头；
//    * 一条记录由若干单字母字段行组成，以 '^' 结束：
//        D 日期 / T 金额 / U 金额（备用） / P 收款方 / M 备注 / L 类别 /
//        N 编号 / C 已清算状态 / A 地址行（可多行）；
//    * 金额支持前导与尾随空白、千位分隔逗号、括号负数与显式正负号；
//    * 日期支持 MM/DD/YYYY、M/D/YY、YYYY-MM-DD 与 DD/MM/YYYY（由选项决定）；
//    * 写出时保持字段顺序稳定，便于 diff 与往返。
// ============================================================================
#ifndef ASL_FORMATS_QIF_H
#define ASL_FORMATS_QIF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>QIF 记录（一笔交易）。</summary>
    struct QifRecord
    {
        /// <summary>日期原文（未解析）。</summary>
        String Date;
        /// <summary>金额原文（未解析）。</summary>
        String Amount;
        /// <summary>收款方/交易对方。</summary>
        String Payee;
        /// <summary>备注。</summary>
        String Memo;
        /// <summary>类别（可含 "/" 拆分类别）。</summary>
        String Category;
        /// <summary>支票号/编号。</summary>
        String Number;
        /// <summary>清算状态原文（"X"、"*" 或空）。</summary>
        String Cleared;
        /// <summary>地址行（按出现顺序）。</summary>
        Collections::List<String> Address;
        /// <summary>未识别的字段（字段字母 + 内容），保留以便往返。</summary>
        Collections::List<std::pair<char, String>> Extra;
    };

    /// <summary>QIF 文档。</summary>
    struct QifDocument
    {
        /// <summary>类型行（如 "Bank"、"CCard"、"Invst"）。</summary>
        String TypeName = String("Bank");
        /// <summary>记录列表。</summary>
        Collections::List<QifRecord> Records;
    };

    /// <summary>QIF 编解码器。</summary>
    class Qif final
    {
    public:
        /// <summary>解析 QIF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, QifDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            QifDocument parsed;
            QifRecord current;
            bool haveRecord = false;
            bool sawType = false;

            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                StringView line = text.SubString(index, end - index);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                if (!line.IsEmpty() && !line.Trim().IsEmpty())
                {
                    if (line.Data()[0] == '!')
                    {
                        const StringView body = line.SubString(1);
                        if (body.StartsWith(StringView("Type:")))
                        {
                            parsed.TypeName = String(body.SubString(5).Trim());
                            sawType = true;
                        }
                    }
                    else if (line.Data()[0] == '^')
                    {
                        if (haveRecord)
                        {
                            parsed.Records.PushBack(std::move(current));
                            current = QifRecord();
                            haveRecord = false;
                        }
                    }
                    else if (line.Length() >= 1)
                    {
                        const char field = line.Data()[0];
                        const StringView value = line.SubString(1);
                        haveRecord = true;
                        switch (field)
                        {
                            case 'D': current.Date = String(value); break;
                            case 'T': current.Amount = String(value); break;
                            case 'P': current.Payee = String(value); break;
                            case 'M': current.Memo = String(value); break;
                            case 'L': current.Category = String(value); break;
                            case 'N': current.Number = String(value); break;
                            case 'C': current.Cleared = String(value); break;
                            case 'A': current.Address.PushBack(String(value)); break;
                            default:
                                current.Extra.PushBack({field, String(value)});
                                break;
                        }
                    }
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            // 末尾记录缺少 '^' 时按容错处理
            if (haveRecord)
            {
                parsed.Records.PushBack(std::move(current));
            }

            if (!sawType && parsed.Records.Count() == 0)
            {
                if (error != nullptr) { *error = String("既没有类型行也没有记录"); }
                return false;
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>生成 QIF 文本。</summary>
        /// <param name="document">文档。</param>
        /// <returns>文本。</returns>
        static String Write(const QifDocument& document)
        {
            String text("!Type:");
            text.Append(document.TypeName.IsEmpty() ? String("Bank") : document.TypeName);
            text.PushBack('\n');
            for (SizeType index = 0; index < document.Records.Count(); ++index)
            {
                const QifRecord& record = document.Records[index];
                if (!record.Date.IsEmpty()) { AppendField(text, 'D', record.Date); }
                if (!record.Amount.IsEmpty()) { AppendField(text, 'T', record.Amount); }
                if (!record.Payee.IsEmpty()) { AppendField(text, 'P', record.Payee); }
                if (!record.Memo.IsEmpty()) { AppendField(text, 'M', record.Memo); }
                if (!record.Category.IsEmpty()) { AppendField(text, 'L', record.Category); }
                if (!record.Number.IsEmpty()) { AppendField(text, 'N', record.Number); }
                if (!record.Cleared.IsEmpty()) { AppendField(text, 'C', record.Cleared); }
                for (SizeType address = 0; address < record.Address.Count(); ++address)
                {
                    AppendField(text, 'A', record.Address[address]);
                }
                for (SizeType extra = 0; extra < record.Extra.Count(); ++extra)
                {
                    AppendField(text, record.Extra[extra].first, record.Extra[extra].second);
                }
                text.Append("^\n");
            }
            return text;
        }

        /// <summary>解析 QIF 金额（千位逗号、括号负数、正负号、尾随空白）。</summary>
        /// <param name="text">金额文本。</param>
        /// <param name="value">输出以分为单位的整数。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseAmount(StringView text, Int64& value) noexcept
        {
            StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            bool negative = false;
            if (trimmed.Length() >= 2 && trimmed.Data()[0] == '(' &&
                trimmed.Data()[trimmed.Length() - 1] == ')')
            {
                negative = true;
                trimmed = trimmed.SubString(1, trimmed.Length() - 2).Trim();
            }
            if (!trimmed.IsEmpty() && (trimmed.Data()[0] == '+' || trimmed.Data()[0] == '-'))
            {
                if (trimmed.Data()[0] == '-') { negative = !negative; }
                trimmed = trimmed.SubString(1).Trim();
            }
            if (trimmed.IsEmpty()) { return false; }
            Int64 whole = 0;
            Int64 cents = 0;
            Int32 fractionDigits = 0;
            bool seenDot = false;
            bool seenDigit = false;
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char c = trimmed.Data()[index];
                if (c == ',')
                {
                    continue;
                }
                if (c == '.')
                {
                    if (seenDot) { return false; }
                    seenDot = true;
                    continue;
                }
                if (c < '0' || c > '9') { return false; }
                seenDigit = true;
                if (seenDot)
                {
                    if (fractionDigits >= 2) { return false; }
                    cents = cents * 10 + static_cast<Int64>(c - '0');
                    ++fractionDigits;
                }
                else
                {
                    whole = whole * 10 + static_cast<Int64>(c - '0');
                }
            }
            if (!seenDigit) { return false; }
            if (fractionDigits == 1) { cents *= 10; }
            value = whole * 100 + cents;
            if (negative) { value = -value; }
            return true;
        }

        /// <summary>解析 QIF 日期为年/月/日。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="year">输出年份（两位年份按 2000 年后的世纪补齐）。</param>
        /// <param name="month">输出月份。</param>
        /// <param name="day">输出日。</param>
        /// <param name="dayFirst">true 表示先行 DD/MM/YYYY 口径。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseDate(StringView text, Int32& year, Int32& month, Int32& day,
                                 bool dayFirst = false) noexcept
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            if (trimmed.IndexOf('-') != InvalidIndex)
            {
                // YYYY-MM-DD：逐段解析
                Int32 parts[3] = {0, 0, 0};
                Int32 partIndex = 0;
                SizeType start = 0;
                while (start <= trimmed.Length() && partIndex < 3)
                {
                    SizeType end = start;
                    while (end < trimmed.Length() && trimmed.Data()[end] != '-') { ++end; }
                    const StringView piece = trimmed.SubString(start, end - start);
                    if (piece.IsEmpty() || !TryParseInt(piece, parts[partIndex])) { return false; }
                    ++partIndex;
                    if (end >= trimmed.Length()) { break; }
                    start = end + 1;
                }
                if (partIndex != 3) { return false; }
                year = parts[0];
                month = parts[1];
                day = parts[2];
                return ValidateDate(year, month, day);
            }
            Int32 first = 0;
            Int32 second = 0;
            Int32 third = 0;
            const SizeType slash1 = trimmed.IndexOf('/');
            if (slash1 == InvalidIndex) { return false; }
            const SizeType slash2 = trimmed.IndexOf('/', slash1 + 1);
            if (slash2 == InvalidIndex) { return false; }
            if (!TryParseInt(trimmed.SubString(0, slash1), first)) { return false; }
            if (!TryParseInt(trimmed.SubString(slash1 + 1, slash2 - slash1 - 1), second))
            {
                return false;
            }
            if (!TryParseInt(trimmed.SubString(slash2 + 1), third)) { return false; }
            if (dayFirst)
            {
                day = first;
                month = second;
            }
            else
            {
                month = first;
                day = second;
            }
            year = third < 100 ? third + 2000 : third;
            return ValidateDate(year, month, day);
        }

    private:
        /// <summary>追加单字母字段行。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="field">字段字母。</param>
        /// <param name="value">字段值。</param>
        static void AppendField(String& text, char field, const String& value)
        {
            text.PushBack(field);
            text.Append(value);
            text.PushBack('\n');
        }

        /// <summary>解析不长的十进制整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseInt(StringView text, Int32& value) noexcept
        {
            if (text.IsEmpty() || text.Length() > 9) { return false; }
            Int32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c < '0' || c > '9') { return false; }
                result = result * 10 + (c - '0');
            }
            value = result;
            return true;
        }

        /// <summary>校验年月日（含闰年）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>合法返回 true。</returns>
        static bool ValidateDate(Int32 year, Int32 month, Int32 day) noexcept
        {
            if (year < 1 || year > 9999) { return false; }
            if (month < 1 || month > 12) { return false; }
            static const Int32 daysInMonth[12] = {31, 28, 31, 30, 31, 30,
                                                  31, 31, 30, 31, 30, 31};
            Int32 limit = daysInMonth[month - 1];
            const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
            if (leap && month == 2) { limit = 29; }
            return day >= 1 && day <= limit;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_QIF_H
