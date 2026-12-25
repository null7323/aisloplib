// ASL/Net/HeaderTokenSplit.h
// HTTP 逗号分隔令牌统计工具
#ifndef ASL_NET_HEADERTOKENSPLIT_H
#define ASL_NET_HEADERTOKENSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 逗号分隔令牌统计工具。</summary>
    class HeaderTokenSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderTokenSplit() = delete;
        /// <summary>统计逗号分隔的非空令牌数（忽略首尾空白）。</summary>
        /// <param name="text">输入头部值。</param>
        /// <returns>令牌个数。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
                SizeType count = 0, start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ',') { continue; }
                    StringView token = text.SubView(start, i - start).Trim();
                    if (!token.IsEmpty()) { ++count; }
                    start = i + 1;
                }
                return count;
        }
        /// <summary>取第 index 个非空令牌的裁剪视图。</summary>
        /// <param name="text">输入头部值。</param>
        /// <param name="index">零基序号。</param>
        /// <returns>令牌视图；越界返回空视图。</returns>
        [[nodiscard]] static StringView At(StringView text, SizeType index) noexcept
        {
                SizeType seen = 0, start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ',') { continue; }
                    StringView token = text.SubView(start, i - start).Trim();
                    if (!token.IsEmpty())
                    {
                        if (seen == index) { return token; }
                        ++seen;
                    }
                    start = i + 1;
                }
                return StringView();
        }
        /// <summary>判定令牌集合中是否含指定令牌（ASCII 大小写不敏感）。</summary>
        /// <param name="text">输入头部值。</param>
        /// <param name="target">目标令牌。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsToken(StringView text, StringView target) noexcept
        {
                SizeType start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ',') { continue; }
                    StringView token = text.SubView(start, i - start).Trim();
                    if (token.Length() == target.Length())
                    {
                        bool equal = true;
                        for (SizeType k = 0; k < token.Length(); ++k)
                        {
                            if ((token[k] | 32) != (target[k] | 32)) { equal = false; break; }
                        }
                        if (equal) { return true; }
                    }
                    start = i + 1;
                }
                return false;
        }
        /// <summary>把两个令牌用逗号连接（空白令牌跳过）。</summary>
        /// <param name="first">第一令牌。</param>
        /// <param name="second">第二令牌。</param>
        /// <returns>连接结果。</returns>
        [[nodiscard]] static String Join(StringView first, StringView second) noexcept
        {
                String result(first);
                if (!first.IsEmpty() && !second.IsEmpty()) { result.PushBack(','); }
                result.Append(second);
                return result;
        }
    };
}
#endif  // ASL_NET_HEADERTOKENSPLIT_H
