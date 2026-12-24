// ASL/IO/PathCommonRoot.h
// 词法路径公共根：按完整路径段求最长公共前缀（支持 / 与 \）
#ifndef ASL_IO_PATHCOMMONROOT_H
#define ASL_IO_PATHCOMMONROOT_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>路径公共根提取工具。</summary>
    class PathCommonRoot final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathCommonRoot() = delete;

        /// <summary>求两条路径的按段公共根。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <param name="output">输出公共根（先清空）。</param>
        /// <returns>输出字节数；无公共段返回 0。</returns>
        static SizeType CommonRoot(StringView left, StringView right, String& output)
        {
            output.Clear();
            output.Reserve(left.Length());
            const SizeType limit = left.Length() < right.Length() ? left.Length() : right.Length();
            SizeType common = 0;
            while (common < limit &&
                   (left[common] == right[common] ||
                    (IsSeparator(left[common]) && IsSeparator(right[common]))))
            {
                ++common;
            }
            if (common == 0) { return 0; }
            if (common == left.Length() && common == right.Length())
            {
                Append(left, common, output);
                return output.Length();
            }
            SizeType cut = 0;
            for (SizeType index = common; index > 0; --index)
            {
                if (IsSeparator(left[index - 1]) && IsSeparator(right[index - 1]))
                {
                    cut = index - 1;
                    break;
                }
            }
            if (common == left.Length() && common < right.Length() &&
                IsSeparator(right[common]))
            {
                cut = common;
            }
            else if (common == right.Length() && common < left.Length() &&
                     IsSeparator(left[common]))
            {
                cut = common;
            }
            if (cut == 0)
            {
                if (IsSeparator(left[0]) && IsSeparator(right[0]))
                {
                    output.PushBack('/');
                    return 1;
                }
                return 0;
            }
            Append(left, cut, output);
            return output.Length();
        }

    private:
        /// <summary>是否为路径分隔符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是分隔符返回 true。</returns>
        [[nodiscard]] static bool IsSeparator(char ch) noexcept
        {
            return ch == '/' || ch == '\\';
        }

        /// <summary>追加前 count 个字符。</summary>
        /// <param name="text">源视图。</param>
        /// <param name="count">字符数。</param>
        /// <param name="output">目标字符串。</param>
        static void Append(StringView text, SizeType count, String& output)
        {
            for (SizeType i = 0; i < count; ++i) { output.PushBack(text[i]); }
        }
    };
}  // namespace ASL::IO

#endif  // ASL_IO_PATHCOMMONROOT_H
