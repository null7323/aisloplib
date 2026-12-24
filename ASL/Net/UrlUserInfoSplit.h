// ASL/Net/UrlUserInfoSplit.h
// URL authority 用户信息拆分工具
#ifndef ASL_NET_URLUSERINFOSPLIT_H
#define ASL_NET_URLUSERINFOSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>URL authority 用户信息拆分工具内核。</summary>
    class UrlUserInfoSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlUserInfoSplit() = delete;
        /// <summary>按最后一个 @ 拆分用户信息与主机端口。</summary>
        /// <param name="authority">URL authority 部分。</param>
        /// <param name="userInfo">输出用户信息视图。</param>
        /// <param name="hostPort">输出 host:port 视图。</param>
        /// <returns>无返回值。</returns>
        static void Split(StringView authority, StringView& userInfo, StringView& hostPort)
        {
            SizeType at = authority.Length();
            for (SizeType i = authority.Length(); i > 0; --i)
            {
                if (authority[i - 1] == '@') { at = i - 1; break; }
            }
            userInfo = authority.SubView(0, at);
            hostPort = (at < authority.Length()) ? authority.SubView(at + 1) : authority;
        }
        /// <summary>按首个冒号拆分用户名与密码。</summary>
        /// <param name="userInfo">用户信息文本。</param>
        /// <param name="user">输出用户名。</param>
        /// <param name="password">输出密码（无冒号时为空）。</param>
        /// <returns>无返回值。</returns>
        static void SplitUserInfo(StringView userInfo, StringView& user, StringView& password)
        {
            SizeType colon = 0;
            while (colon < userInfo.Length() && userInfo[colon] != ':') { ++colon; }
            user = userInfo.SubView(0, colon);
            password = (colon < userInfo.Length()) ? userInfo.SubView(colon + 1) : StringView();
        }
        /// <summary>判断 authority 是否包含用户信息。</summary>
        /// <param name="authority">URL authority 部分。</param>
        /// <returns>包含 @ 返回 true。</returns>
        [[nodiscard]] static bool HasCredentials(StringView authority) noexcept
        {
            const SizeType authorityLength = authority.Length();
            for (SizeType i = 0; i < authorityLength; ++i)
            {
                if (authority[i] == '@') { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_NET_URLUSERINFOSPLIT_H
