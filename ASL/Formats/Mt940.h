#pragma once

// ============================================================================
//  ASL/Formats/Mt940.h
//  SWIFT MT940 客户对账单读写（:20:/:25:/:28C:/:60F:/:61:/:86:/:62F:）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>MT940 余额字段（:60F:/:62F:）。</summary>
    struct Mt940Balance
    {
        /// <summary>借贷标记（C=贷方，D=借方）。</summary>
        String Mark = String("C");
        /// <summary>日期（YYMMDD）。</summary>
        String Date;
        /// <summary>货币代码（ISO 4217）。</summary>
        String Currency;
        /// <summary>金额（以文本保存的定点小数）。</summary>
        String Amount;
    };

    /// <summary>MT940 交易明细（:61: 与 :86:）。</summary>
    struct Mt940Transaction
    {
        /// <summary>起息日（YYMMDD）。</summary>
        String ValueDate;
        /// <summary>记账日（YYMMDD，可空）。</summary>
        String EntryDate;
        /// <summary>借贷标记（C/D）。</summary>
        String Mark = String("C");
        /// <summary>金额文本。</summary>
        String Amount;
        /// <summary>交易类型代码（如 NTRF）。</summary>
        String Type;
        /// <summary>客户参考。</summary>
        String Reference;
        /// <summary>附加说明（:86: 原文，保留换行）。</summary>
        String Details;
    };

    /// <summary>MT940 对账单文档。</summary>
    struct Mt940Document
    {
        /// <summary>交易参考号（:20:）。</summary>
        String TransactionReference;
        /// <summary>账号（:25:）。</summary>
        String AccountId;
        /// <summary>对账单号（:28C: 斜杠前）。</summary>
        String StatementNumber;
        /// <summary>页序号（:28C: 斜杠后）。</summary>
        String SequenceNumber;
        /// <summary>期初余额（:60F:/:60M:）。</summary>
        Mt940Balance Opening;
        /// <summary>期末余额（:62F:/:62M:）。</summary>
        Mt940Balance Closing;
        /// <summary>交易列表。</summary>
        Collections::List<Mt940Transaction> Transactions;
    };

    /// <summary>MT940 对账单编解码器。</summary>
    class Mt940 final
    {
    public:
        /// <summary>解析 MT940 文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, Mt940Document& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Mt940Document document;
            bool sawOpening = false;
            bool sawClosing = false;
            bool sawEnd = false;
            SizeType start = 0;
            const SizeType inputLength = input.Length();
            while (start < inputLength)
            {
                SizeType end = start;
                while (end < input.Length() && input[end] != '\n') { ++end; }
                StringView line(input.Data() + start, end - start);
                if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                {
                    line = line.SubView(0, line.Length() - 1);
                }
                start = end < input.Length() ? end + 1 : input.Length();
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                if (line.Equals(StringView("-")))
                {
                    sawEnd = true;
                    break;
                }
                if (line.Length() < 5 || line[0] != ':')
                {
                    return Fail(error, "invalid MT940 line");
                }
                const SizeType colon = line.IndexOf(':', 1);
                if (colon == InvalidIndex) { return Fail(error, "missing tag terminator"); }
                const StringView tag = line.SubView(1, colon - 1);
                const StringView value = line.SubView(colon + 1);
                if (tag.Equals(StringView("20")))
                {
                    document.TransactionReference = String(value);
                }
                else if (tag.Equals(StringView("25")))
                {
                    document.AccountId = String(value);
                }
                else if (tag.Equals(StringView("28C")))
                {
                    const SizeType slash = value.IndexOf('/');
                    if (slash == InvalidIndex)
                    {
                        document.StatementNumber = String(value);
                    }
                    else
                    {
                        document.StatementNumber = String(value.SubView(0, slash));
                        document.SequenceNumber = String(value.SubView(slash + 1));
                    }
                }
                else if (tag.Equals(StringView("60F")) || tag.Equals(StringView("60M")))
                {
                    if (!ParseBalance(value, document.Opening))
                    {
                        return Fail(error, "invalid opening balance");
                    }
                    sawOpening = true;
                }
                else if (tag.Equals(StringView("62F")) || tag.Equals(StringView("62M")))
                {
                    if (!ParseBalance(value, document.Closing))
                    {
                        return Fail(error, "invalid closing balance");
                    }
                    sawClosing = true;
                }
                else if (tag.Equals(StringView("61")))
                {
                    Mt940Transaction transaction;
                    if (!ParseTransaction(value, transaction))
                    {
                        return Fail(error, "invalid transaction line");
                    }
                    document.Transactions.PushBack(std::move(transaction));
                }
                else if (tag.Equals(StringView("86")))
                {
                    if (document.Transactions.IsEmpty())
                    {
                        return Fail(error, "details without transaction");
                    }
                    Mt940Transaction& last = document.Transactions[document.Transactions.Count() - 1];
                    if (!last.Details.IsEmpty()) { last.Details.PushBack('\n'); }
                    last.Details.Append(String(value));
                }
            }
            if (!sawOpening || !sawClosing || !sawEnd)
            {
                return Fail(error, "incomplete MT940 message");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 MT940 文本；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const Mt940Document& document)
        {
            if (document.TransactionReference.IsEmpty() || document.AccountId.IsEmpty())
            {
                return String();
            }
            String output;
            output.Append(String(":20:") + document.TransactionReference + String("\n"));
            output.Append(String(":25:") + document.AccountId + String("\n"));
            output.Append(String(":28C:") + document.StatementNumber);
            if (!document.SequenceNumber.IsEmpty())
            {
                output.Append(String("/") + document.SequenceNumber);
            }
            output.Append(String("\n:60F:"));
            AppendBalance(document.Opening, output);
            output.PushBack('\n');
            for (SizeType i = 0; i < document.Transactions.Count(); ++i)
            {
                const Mt940Transaction& t = document.Transactions[i];
                if (t.ValueDate.IsEmpty() || t.Amount.IsEmpty() ||
                    (t.Mark != String("C") && t.Mark != String("D")))
                {
                    return String();
                }
                output.Append(String(":61:") + t.ValueDate + t.EntryDate + t.Mark +
                              t.Amount + t.Type + t.Reference + String("\n"));
                if (!t.Details.IsEmpty())
                {
                    output.Append(String(":86:") + t.Details + String("\n"));
                }
            }
            output.Append(String(":62F:"));
            AppendBalance(document.Closing, output);
            output.Append(String("\n-\n"));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void AppendBalance(const Mt940Balance& balance, String& output)
        {
            output.Append(balance.Mark);
            output.Append(balance.Date);
            output.Append(balance.Currency);
            output.Append(balance.Amount);
        }

        [[nodiscard]] static bool ParseBalance(StringView value, Mt940Balance& balance)
        {
            if (value.Length() < 10) { return false; }
            const char mark = value[0];
            if (mark != 'C' && mark != 'D') { return false; }
            balance.Mark = String(1, mark);
            balance.Date = String(value.SubView(1, 6));
            balance.Currency = String(value.SubView(7, 3));
            balance.Amount = String(value.SubView(10));
            return !balance.Amount.IsEmpty() && ValidAmount(balance.Amount);
        }

        [[nodiscard]] static bool ParseTransaction(StringView value,
                                                   Mt940Transaction& transaction)
        {
            if (value.Length() < 13) { return false; }
            transaction.ValueDate = String(value.SubView(0, 6));
            SizeType pos = 6;
            if (value[pos] != 'C' && value[pos] != 'D')
            {
                if (pos + 4 > value.Length()) { return false; }
                transaction.EntryDate = String(value.SubView(pos, 4));
                pos += 4;
            }
            if (pos >= value.Length()) { return false; }
            const char mark = value[pos++];
            if (mark != 'C' && mark != 'D') { return false; }
            transaction.Mark = String(1, mark);
            SizeType amountEnd = pos;
            while (amountEnd < value.Length() &&
                   ((value[amountEnd] >= '0' && value[amountEnd] <= '9') ||
                    value[amountEnd] == ','))
            {
                ++amountEnd;
            }
            if (amountEnd == pos) { return false; }
            transaction.Amount = String(value.SubView(pos, amountEnd - pos));
            if (!ValidAmount(transaction.Amount)) { return false; }
            pos = amountEnd;
            if (pos < value.Length() && value[pos] != ' ')
            {
                const SizeType typeEnd = value.IndexOf(' ', pos);
                if (typeEnd != InvalidIndex)
                {
                    transaction.Type = String(value.SubView(pos, typeEnd - pos));
                    pos = typeEnd;
                }
                else
                {
                    const SizeType typeLength = value.Length() - pos > 4 ? 4 : value.Length() - pos;
                    transaction.Type = String(value.SubView(pos, typeLength));
                    pos += typeLength;
                }
            }
            transaction.Reference = String(value.SubView(pos).Trim());
            return true;
        }

        [[nodiscard]] static bool ValidAmount(StringView text)
        {
            bool comma = false;
            bool digit = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == ',')
                {
                    if (comma) { return false; }
                    comma = true;
                    continue;
                }
                if (text[i] < '0' || text[i] > '9') { return false; }
                digit = true;
            }
            return digit;
        }
    };
}  // namespace ASL::Formats
