// ASL/Net/HeaderValueTrim.h
// HTTP 头部值空白裁剪工具
#ifndef ASL_NET_HEADERVALUETRIM_H
#define ASL_NET_HEADERVALUETRIM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 头部值空白裁剪工具。</summary>
    class HeaderValueTrim final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderValueTrim() = delete;
        /// <summary>HTTP 头部值空白裁剪（原地修改）。</summary>
        /// <param name="value">待处理字符串。</param>
        /// <returns>无返回值。</returns>
        static void Apply(String& value) noexcept
        {
                SizeType begin = 0;
                while (begin < value.Length() && (value[begin] == ' ' || value[begin] == '\t')) { ++begin; }
                SizeType end = value.Length();
                while (end > begin && (value[end - 1] == ' ' || value[end - 1] == '\t')) { --end; }
                value = value.SubString(begin, end - begin);
        }
        /// <summary>HTTP 头部值空白裁剪并返回新串。</summary>
        /// <param name="input">输入视图。</param>
        /// <returns>处理结果。</returns>
        [[nodiscard]] static String Convert(StringView input) noexcept
        {
                String copy(input);
                Apply(copy);
                return copy;
        }
        /// <summary>判定两个字符串经处理后的结果是否一致。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool Equivalent(StringView left, StringView right) noexcept
        {
            return Convert(left) == Convert(right);
        }
        /// <summary>判定文本经裁剪后是否为空。</summary>
        /// <param name="input">输入视图。</param>
        /// <returns>结果为空返回 true。</returns>
        [[nodiscard]] static bool IsEmpty(StringView input) noexcept
        {
            return Convert(input).IsEmpty();
        }
    };
}
#endif  // ASL_NET_HEADERVALUETRIM_H
