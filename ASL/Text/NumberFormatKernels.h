// ASL/Text/NumberFormatKernels.h
// 整数快速格式化与分组内核
#ifndef ASL_TEXT_NUMBERFORMATKERNELS_H
#define ASL_TEXT_NUMBERFORMATKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>整数快速格式化与分组内核内核。</summary>
    class NumberFormatKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumberFormatKernels() = delete;
        /// <summary>按 2 至 16 进制格式化无符号整数。</summary>
        /// <param name="value">待格式化数值。</param>
        /// <param name="base">进制。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <returns>追加字符数，进制非法返回 0。</returns>
        static SizeType FormatUInt(UInt64 value, UInt32 base, String& output)
        {
            if (base < 2 || base > 16) { return 0; }
            const char* digits = "0123456789ABCDEF";
            char buf[64];
            SizeType count = 0;
            UInt64 v = value;
            do { buf[count++] = digits[v % base]; v /= base; } while (v != 0);
            const SizeType start = output.Length();
            while (count > 0) { output.PushBack(buf[--count]); }
            return output.Length() - start;
        }
        /// <summary>定宽右对齐格式化十进制整数。</summary>
        /// <param name="value">待格式化数值。</param>
        /// <param name="width">最小宽度。</param>
        /// <param name="pad">填充字符。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <returns>追加字符数。</returns>
        static SizeType FormatPadded(UInt64 value, SizeType width, char pad, String& output)
        {
            const SizeType start = output.Length();
            String tmp;
            FormatUInt(value, 10, tmp);
            for (SizeType i = tmp.Length(); i < width; ++i) { output.PushBack(pad); }
            for (SizeType i = 0; i < tmp.Length(); ++i) { output.PushBack(tmp[i]); }
            return output.Length() - start;
        }
        /// <summary>按千位分组格式化十进制整数。</summary>
        /// <param name="value">待格式化数值。</param>
        /// <param name="separator">分组分隔符。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <returns>追加字符数。</returns>
        static SizeType ThousandsGroup(UInt64 value, char separator, String& output)
        {
            const SizeType start = output.Length();
            String tmp;
            FormatUInt(value, 10, tmp);
            for (SizeType i = 0; i < tmp.Length(); ++i)
            {
                if (i > 0 && (tmp.Length() - i) % 3 == 0) { output.PushBack(separator); }
                output.PushBack(tmp[i]);
            }
            return output.Length() - start;
        }
    };
}
#endif  // ASL_TEXT_NUMBERFORMATKERNELS_H
