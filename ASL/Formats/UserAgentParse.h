// ASL/Formats/UserAgentParse.h
// User-Agent 关键字识别
#ifndef ASL_FORMATS_USERAGENTPARSE_H
#define ASL_FORMATS_USERAGENTPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>User-Agent 识别结果。</summary>
    struct UserAgentParseInfo
    {
        /// <summary>浏览器名：Edge / Opera / Chrome / Firefox / Safari / Other。</summary>
        String Browser;
        /// <summary>浏览器主版本号文本；取不到为空串。</summary>
        String Version;
        /// <summary>操作系统：Windows / macOS / Linux / Android / iOS / Unknown。</summary>
        String OperatingSystem;
        /// <summary>是否移动端。</summary>
        bool IsMobile = false;
    };

    /// <summary>User-Agent 解析器。</summary>
    /// <remarks>
    /// 纯关键字匹配，不做完整 UA 数据库。判断顺序很重要：Edge 与 Opera 的 UA
    /// 都含 Chrome 字样，iOS 上的 Chrome 也含 Safari，所以必须从最具体的开始判。
    /// </remarks>
    class UserAgentParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UserAgentParse() = delete;

        /// <summary>解析 User-Agent。</summary>
        /// <param name="userAgent">头值。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>非空输入返回 true。</returns>
        static bool Parse(StringView userAgent, UserAgentParseInfo& info)
        {
            if (userAgent.IsEmpty()) { return false; }
            UserAgentParseInfo result;
            result.Browser = DetectBrowser(userAgent);
            result.OperatingSystem = DetectOperatingSystem(userAgent);
            result.IsMobile = IsMobileAgent(userAgent);
            result.Version = VersionOf(userAgent, VersionToken(result.Browser));
            info = std::move(result);
            return true;
        }

        /// <summary>识别浏览器名。</summary>
        /// <param name="userAgent">头值。</param>
        /// <returns>浏览器名；认不出返回 Other。</returns>
        static String DetectBrowser(StringView userAgent)
        {
            if (userAgent.Contains(StringView("Edg/")) || userAgent.Contains(StringView("Edge/")))
            {
                return String("Edge");
            }
            if (userAgent.Contains(StringView("OPR/")) || userAgent.Contains(StringView("Opera")))
            {
                return String("Opera");
            }
            if (userAgent.Contains(StringView("Chrome/"))) { return String("Chrome"); }
            if (userAgent.Contains(StringView("Firefox/"))) { return String("Firefox"); }
            if (userAgent.Contains(StringView("Safari/"))) { return String("Safari"); }
            return String("Other");
        }

        /// <summary>识别操作系统。</summary>
        /// <param name="userAgent">头值。</param>
        /// <returns>系统名；认不出返回 Unknown。</returns>
        static String DetectOperatingSystem(StringView userAgent)
        {
            if (userAgent.Contains(StringView("Android"))) { return String("Android"); }
            if (userAgent.Contains(StringView("iPhone")) || userAgent.Contains(StringView("iPad"))
                || userAgent.Contains(StringView("iPod")))
            {
                return String("iOS");
            }
            if (userAgent.Contains(StringView("Windows"))) { return String("Windows"); }
            if (userAgent.Contains(StringView("Mac OS X")) || userAgent.Contains(StringView("Macintosh")))
            {
                return String("macOS");
            }
            if (userAgent.Contains(StringView("Linux"))) { return String("Linux"); }
            return String("Unknown");
        }

    private:
        /// <summary>判断是否移动端。</summary>
        /// <param name="userAgent">头值。</param>
        /// <returns>含移动端关键字返回 true。</returns>
        static bool IsMobileAgent(StringView userAgent) noexcept
        {
            return userAgent.Contains(StringView("Mobile")) || userAgent.Contains(StringView("Android"))
                || userAgent.Contains(StringView("iPhone"));
        }

        /// <summary>取浏览器名对应的版本关键字。</summary>
        /// <param name="browser">浏览器名。</param>
        /// <returns>形如 Chrome/ 的文本；Other 返回空串。</returns>
        static String VersionToken(const String& browser)
        {
            if (browser == String("Edge")) { return String("Edg/"); }
            if (browser == String("Opera")) { return String("OPR/"); }
            if (browser == String("Chrome")) { return String("Chrome/"); }
            if (browser == String("Firefox")) { return String("Firefox/"); }
            if (browser == String("Safari")) { return String("Version/"); }
            return String();
        }

        /// <summary>取版本号文本。</summary>
        /// <param name="userAgent">头值。</param>
        /// <param name="token">版本关键字。</param>
        /// <returns>数字与点组成的版本串；取不到为空串。</returns>
        static String VersionOf(StringView userAgent, const String& token)
        {
            if (token.IsEmpty()) { return String(); }
            const SizeType position = userAgent.IndexOf(token.View());
            if (position == StringView::NPos) { return String(); }
            const StringView rest = userAgent.SubString(position + token.Length());
            SizeType length = 0;
            while (length < rest.Length())
            {
                const char ch = rest.Data()[length];
                if ((ch >= '0' && ch <= '9') || ch == '.') { ++length; }
                else { break; }
            }
            return String(rest.SubString(0, length));
        }
    };
}
#endif  // ASL_FORMATS_USERAGENTPARSE_H
