// ASL/IO/FileExtIs.h
// 扩展名大小写不敏感匹配
#ifndef ASL_IO_FILEEXTIS_H
#define ASL_IO_FILEEXTIS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>扩展名大小写不敏感匹配工具。</summary>
    class FileExtIs final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileExtIs() = delete;
        /// <summary>判断路径扩展名是否与给定扩展名一致（忽略大小写与前导点）。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="extension">目标扩展名，可带前导点。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView path, StringView extension)
        {
            SizeType start = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (path[i] == '/' || path[i] == '\\') { start = i + 1; }
            }
            SizeType dot = InvalidIndex;
            for (SizeType i = path.Length(); i > start + 1; --i)
            {
                if (path[i - 1] == '.') { dot = i - 1; break; }
            }
            if (dot == InvalidIndex || dot + 1 >= path.Length()) { return false; }
            SizeType extStart = 0;
            if (!extension.IsEmpty() && extension[0] == '.') { extStart = 1; }
            if (dot + 1 + (extension.Length() - extStart) != path.Length()) { return false; }
            for (SizeType i = extStart; i < extension.Length(); ++i)
            {
                if (Lower(extension[i]) != Lower(path[dot + 1 + (i - extStart)])) { return false; }
            }
            return true;
        }
    private:
        /// <summary>把 ASCII 大写字母转为小写。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }

        public:
        /// <summary>把浮点数转为 Q16.16 定点数（截断，损失小数精度）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>定点表示。</returns>
        [[nodiscard]] static Int32 FixedFromDouble(double value) noexcept
        {
            return static_cast<Int32>(value * 65536.0);
        }

        /// <summary>把 Q16.16 定点数转为浮点数。</summary>
        /// <param name="value">定点表示。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] static double FixedToDouble(Int32 value) noexcept
        {
            return static_cast<double>(value) / 65536.0;
        }

        /// <summary>Q16.16 定点乘法（64 位中间量，末端四舍五入）。</summary>
        /// <param name="left">左侧定点数。</param>
        /// <param name="right">右侧定点数。</param>
        /// <returns>乘积定点数。</returns>
        [[nodiscard]] static Int32 FixedMul(Int32 left, Int32 right) noexcept
        {
            return static_cast<Int32>((static_cast<Int64>(left) * static_cast<Int64>(right) + 32768) >> 16);
        }

        /// <summary>Q16.16 定点除法；除数为 0 返回 0。</summary>
        /// <param name="left">被除数。</param>
        /// <param name="right">除数。</param>
        /// <returns>商的定点数。</returns>
        [[nodiscard]] static Int32 FixedDiv(Int32 left, Int32 right) noexcept
        {
            return right == 0 ? 0 : static_cast<Int32>((static_cast<Int64>(left) << 16) / right);
        }

        /// <summary>Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。</summary>
        /// <param name="value">非负定点数。</param>
        /// <returns>平方根定点数；负数返回 0。</returns>
        [[nodiscard]] static Int32 FixedSqrt(Int32 value) noexcept
        {
            if (value <= 0) { return 0; }
            Int64 x = static_cast<Int64>(value);
            Int64 guess = x < 65536 ? 65536 : x;
            for (int i = 0; i < 12; ++i)
            {
                guess = (guess + (static_cast<Int64>(value) << 16) / guess) >> 1;
            }
            return static_cast<Int32>(guess);
        }

    };
}
#endif  // ASL_IO_FILEEXTIS_H
