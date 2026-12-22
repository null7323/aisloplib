// ASL/Text/NewlineCountScan.h
// 换行风格与行数统计
#ifndef ASL_TEXT_NEWLINECOUNTSCAN_H
#define ASL_TEXT_NEWLINECOUNTSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>行数与换行风格统计（单遍扫描）。</summary>
    /// <remarks>
    /// CRLF 需要回退判断，用"上一个字节是否为 CR"的状态位代替回溯，
    /// 因此整段文本只读一遍即可得到行数、CR/LF/CRLF 三种换行各自的计数。
    /// </remarks>
    class NewlineCountScan final
    {
    public:
        /// <summary>换行统计结果。</summary>
        struct Result
        {
            /// <summary>行数（末行无换行也算一行）。</summary>
            SizeType Lines = 0;
            /// <summary>CRLF 序列个数。</summary>
            SizeType Crlf = 0;
            /// <summary>孤立 LF 个数。</summary>
            SizeType Lf = 0;
            /// <summary>孤立 CR 个数。</summary>
            SizeType Cr = 0;
            /// <summary>是否全部为 CRLF。</summary>
            [[nodiscard]] bool IsPureCrlf() const noexcept
            {
                return Lines > 0 && Crlf > 0 && Lf == 0 && Cr == 0;
            }
        };
        /// <summary>静态类，禁止实例化。</summary>
        NewlineCountScan() = delete;
        /// <summary>扫描文本的换行信息。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">长度。</param>
        /// <returns>统计结果；空文本行数为 0。</returns>
        [[nodiscard]] static Result Scan(const char* text, SizeType length) noexcept
        {
            Result result;
            if (text == nullptr || length == 0) { return result; }
            bool previousCr = false;
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = text[i];
                if (ch == '\r')
                {
                    if (previousCr)
                    {
                        ++result.Cr;
                        ++result.Lines;
                    }
                    previousCr = true;
                    continue;
                }
                if (ch == '\n')
                {
                    if (previousCr)
                    {
                        ++result.Crlf;
                        previousCr = false;
                    }
                    else
                    {
                        ++result.Lf;
                    }
                    ++result.Lines;
                    continue;
                }
                if (previousCr)
                {
                    ++result.Cr;
                    ++result.Lines;
                    previousCr = false;
                }
            }
            if (previousCr)
            {
                ++result.Cr;
                ++result.Lines;
            }
            if (length > 0)
            {
                if (text[length - 1] != '\n' && text[length - 1] != '\r') { ++result.Lines; }
                else if (result.Lines == 0) { ++result.Lines; }
            }
            return result;
        }
    };
}
#endif  // ASL_TEXT_NEWLINECOUNTSCAN_H
