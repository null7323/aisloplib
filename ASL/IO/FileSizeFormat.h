// ASL/IO/FileSizeFormat.h
// 文件大小可读格式化工具
#ifndef ASL_IO_FILESIZEFORMAT_H
#define ASL_IO_FILESIZEFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>文件大小可读格式化工具内核。</summary>
    class FileSizeFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileSizeFormat() = delete;
        /// <summary>按 1024 进制格式化为 B/KiB/MiB/GiB。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt64 bytes, String& output)
        {
            output.Clear();
            static const char* units[] = { "B", "KiB", "MiB", "GiB", "TiB" };
            double value = static_cast<double>(bytes);
            SizeType unit = 0;
            while (value >= 1024.0 && unit + 1 < 5) { value /= 1024.0; ++unit; }
            char digits[32]; SizeType n = 0;
            if (unit == 0)
            {
                UInt64 v = bytes;
                do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
            }
            else
            {
                const UInt64 scaled = static_cast<UInt64>(value * 100.0 + 0.5);
                digits[n++] = static_cast<char>('0' + scaled % 10u);
                digits[n++] = static_cast<char>('0' + (scaled / 10u) % 10u);
                digits[n++] = '.';
                digits[n++] = static_cast<char>('0' + (scaled / 100u) % 10u);
            }
            while (n > 0) { output.PushBack(digits[--n]); }
            for (SizeType i = 0; units[unit][i] != '\0'; ++i) { output.PushBack(units[unit][i]); }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_FILESIZEFORMAT_H
