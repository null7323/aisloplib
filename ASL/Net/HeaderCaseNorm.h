// ASL/Net/HeaderCaseNorm.h
// HTTP 头部名规范化工具
#ifndef ASL_NET_HEADERCASENORM_H
#define ASL_NET_HEADERCASENORM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 头部名规范化工具。</summary>
    class HeaderCaseNorm final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderCaseNorm() = delete;
        /// <summary>HTTP 头部名规范化（原地修改）。</summary>
        /// <param name="name">待处理字符串。</param>
        /// <returns>无返回值。</returns>
        static void Apply(String& name) noexcept
        {
                for (SizeType i = 0; i < name.Length(); ++i)
                {
                    if (name[i] >= 'A' && name[i] <= 'Z') { name[i] = static_cast<char>(name[i] + 32); }
                }
        }
        /// <summary>HTTP 头部名规范化并返回新串。</summary>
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
#endif  // ASL_NET_HEADERCASENORM_H
