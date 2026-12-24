// ASL/IO/TextLineOps.h
// 行切分、公共前后缀与行号工具
#ifndef ASL_IO_TEXTLINEOPS_H
#define ASL_IO_TEXTLINEOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>行切分、公共前后缀与行号工具。</summary>
    class TextLineOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TextLineOps() = delete;
        /// <summary>按换行符切分文本（保留空行）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="lines">输出行数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>行数，容量不足返回 0，空文本返回 0。</returns>
        static SizeType SplitLines(StringView text, StringView* lines, SizeType capacity)
        {
            if (text.IsEmpty()) { return 0; }
            SizeType count = 0, start = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == '\n')
                {
                    if (i == text.Length() && i == start) { break; }
                    if (count >= capacity) { return 0; }
                    SizeType end = i;
                    if (end > start && text[end - 1] == '\r') { --end; }
                    lines[count++] = text.SubView(start, end - start);
                    start = i + 1;
                }
            }
            return count;
        }
        /// <summary>求两块文本公共行前缀行数。</summary>
        /// <param name="a">第一文本。</param>
        /// <param name="b">第二文本。</param>
        /// <returns>公共行数。</returns>
        [[nodiscard]] static SizeType CommonPrefixLines(StringView a, StringView b) noexcept
        {
            SizeType ia = 0, ib = 0, count = 0;
            while (true)
            {
                if (ia >= a.Length() || ib >= b.Length()) { break; }
                SizeType ea = ia;
                while (ea < a.Length() && a[ea] != '\n') { ++ea; }
                SizeType eb = ib;
                while (eb < b.Length() && b[eb] != '\n') { ++eb; }
                SizeType la = ea - ia, lb = eb - ib;
                if (la > 0 && a[ia + la - 1] == '\r') { --la; }
                if (lb > 0 && b[ib + lb - 1] == '\r') { --lb; }
                if (la != lb || a.SubView(ia, la) != b.SubView(ib, lb)) { break; }
                ++count;
                ia = (ea < a.Length()) ? ea + 1 : a.Length();
                ib = (eb < b.Length()) ? eb + 1 : b.Length();
            }
            return count;
        }
        /// <summary>给每行加 "1: " 形式前缀。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType NumberLines(StringView text, String& output)
        {
            output.Clear();
            SizeType lineNo = 1, i = 0;
            while (i < text.Length())
            {
                char digits[12]; SizeType n = 0; SizeType v = lineNo;
                do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
                while (n > 0) { output.PushBack(digits[--n]); }
                output.PushBack(':'); output.PushBack(' ');
                while (i < text.Length() && text[i] != '\n') { output.PushBack(text[i++]); }
                if (i < text.Length()) { output.PushBack('\n'); ++i; }
                ++lineNo;
            }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_TEXTLINEOPS_H
