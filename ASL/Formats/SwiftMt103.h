// ASL/Formats/SwiftMt103.h
// SWIFT MT103 单笔客户汇款报文关键字段
#ifndef ASL_FORMATS_SWIFTMT103_H
#define ASL_FORMATS_SWIFTMT103_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MT103 报文关键字段。</summary>
    struct SwiftMt103Fields
    {
        /// <summary>发报行 BIC（块 1 逻辑终端地址的前 8 位）。</summary>
        String SenderBic;
        /// <summary>收报行 BIC（块 2 逻辑终端地址的前 8 位）。</summary>
        String ReceiverBic;
        /// <summary>报文类型（块 2 中的三位数字，MT103 为 103）。</summary>
        String MessageType;
        /// <summary>发报行参考号（:20: 字段）。</summary>
        String Reference;
        /// <summary>起息日 YYMMDD（:32A: 字段前 6 位）。</summary>
        String ValueDate;
        /// <summary>币种三字母（:32A: 字段第 7 至第 9 位）。</summary>
        String Currency;
        /// <summary>金额文本（:32A: 字段剩余部分，保留原始分隔符）。</summary>
        String Amount;
        /// <summary>汇款人信息首行（:50K: 字段）。</summary>
        String OrderingCustomer;
    };

    /// <summary>SWIFT MT103 报文解析器。</summary>
    /// <remarks>
    /// 报文由若干花括号块构成：块 1 是基本报头 {1:F01BANKBEBBXXXX...}，
    /// 块 2 是应用报头 {2:I103BANKDEFFXXXXN}，块 4 是正文并含
    /// ":20:"、":32A:"、":50K:" 等字段行。本解析器只取关键字段，
    /// 不校验 BIC 与金额本身的合法性。
    /// </remarks>
    class SwiftMt103 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SwiftMt103() = delete;
        /// <summary>解析 MT103 报文。</summary>
        /// <param name="text">报文全文。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>报文类型为 103 且取到发报行参考号时返回 true。</returns>
        static bool Parse(StringView text, SwiftMt103Fields& fields)
        {
            const SizeType block1 = text.IndexOf(StringView("{1:"));
            if (block1 == StringView::NPos) { return false; }
            const SizeType block2 = text.IndexOf(StringView("{2:"));
            if (block2 == StringView::NPos) { return false; }
            SwiftMt103Fields result;
            result.SenderBic = String(Slice(text, block1 + 6, 8));
            result.MessageType = String(Slice(text, block2 + 4, 3));
            result.ReceiverBic = String(Slice(text, block2 + 7, 8));
            result.Reference = String(ExtractField(text, StringView(":20:")));
            const StringView reimburse = ExtractField(text, StringView(":32A:"));
            result.ValueDate = String(Slice(reimburse, 0, 6));
            result.Currency = String(Slice(reimburse, 6, 3));
            result.Amount = String(Slice(reimburse, 9, StringView::NPos));
            result.OrderingCustomer = String(ExtractField(text, StringView(":50K:")));
            if (result.MessageType != "103" || result.Reference.IsEmpty()) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>取出形如 ":20:" 的字段值。</summary>
        /// <param name="text">报文全文。</param>
        /// <param name="tag">字段标签，含首尾冒号。</param>
        /// <returns>字段值视图（已去除首尾空白）；字段不存在时返回空视图。</returns>
        [[nodiscard]] static StringView ExtractField(StringView text, StringView tag) noexcept
        {
            const SizeType at = text.IndexOf(tag);
            if (at == StringView::NPos) { return StringView(); }
            const SizeType begin = at + tag.Length();
            SizeType end = begin;
            const SizeType textLength = text.Length();
            while (end < textLength)
            {
                const char ch = text.Data()[end];
                if (ch == '\r' || ch == '\n') { break; }
                ++end;
            }
            return text.SubString(begin, end - begin).Trim();
        }
        /// <summary>判断已解析字段是否构成一笔完整汇款。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>收发报行 BIC 均为 8 位、参考号与三位币种均非空时返回 true。</returns>
        [[nodiscard]] static bool Validate(const SwiftMt103Fields& fields) noexcept
        {
            return fields.SenderBic.Length() == 8 && fields.ReceiverBic.Length() == 8 &&
                !fields.Reference.IsEmpty() && fields.Currency.Length() == 3;
        }
    private:
        /// <summary>安全切片：越界自动截断。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="count">期望长度，可传 NPos 表示到末尾。</param>
        /// <returns>子视图；起始越界时返回空视图。</returns>
        static StringView Slice(StringView text, SizeType start, SizeType count) noexcept
        {
            if (start >= text.Length()) { return StringView(); }
            const SizeType available = text.Length() - start;
            return text.SubString(start, count < available ? count : available);
        }
    };
}
#endif  // ASL_FORMATS_SWIFTMT103_H
