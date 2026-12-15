#pragma once

/// <summary>
/// HTTP User-Agent 字符串的轻量解析器（大小写不敏感子串扫描，不使用正则）。
/// </summary>
/// <remarks>
/// 识别 Chrome / Edge / Firefox / Safari / Opera 五种浏览器，Windows 10/11、
/// macOS、Android、iOS、Linux 五类操作系统，标注 iPhone / iPad / Android
/// 三种设备，并用 bot / crawler / spider / slurp 关键词标注爬虫。
/// 头文件自包含：仅依赖 ../../Core/Types.h 与 ../../String.h。
/// </remarks>

#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Net::Http
{
    /// <summary>一次 User-Agent 解析的结果。</summary>
    struct UserAgentInfo final
    {
        /// <summary>浏览器名称：Chrome / Edge / Firefox / Safari / Opera；未识别为 "Unknown"。</summary>
        String Browser;

        /// <summary>浏览器版本，自 Name/x.y.z 提取且最多三段；未识别为 "Unknown"。</summary>
        String BrowserVersion;

        /// <summary>操作系统名称：Windows 10 / Windows 11 / macOS / Android / iOS / Linux；未识别为 "Unknown"。</summary>
        String Os;

        /// <summary>操作系统版本；未识别为 "Unknown"。</summary>
        String OsVersion;

        /// <summary>设备类型：空串 / "iPhone" / "Android" / "iPad"。</summary>
        String Device;

        /// <summary>是否命中 bot / crawler / spider / slurp 关键词。</summary>
        bool IsBot = false;
    };

    /// <summary>无状态的 User-Agent 解析器；所有方法在类内定义，天然头文件自包含。</summary>
    class UserAgentParser final
    {
    public:
        /// <summary>解析一个 User-Agent 字符串。</summary>
        /// <param name="userAgent">原始 User-Agent，允许空视图或 nullptr 构造的视图。</param>
        /// <returns>
        /// 解析结果。空输入或全部未识别时，Browser / BrowserVersion / Os / OsVersion
        /// 均为 "Unknown"，Device 为空串，IsBot 为 false；任何输入都不抛异常。
        /// </returns>
        [[nodiscard]] static UserAgentInfo Parse(StringView userAgent)
        {
            UserAgentInfo info;
            info.Browser = "Unknown";
            info.BrowserVersion = "Unknown";
            info.Os = "Unknown";
            info.OsVersion = "Unknown";

            // 大小写不敏感的唯一入口：复制后原地转小写，后续全部按小写扫描。
            String lowered(userAgent);
            lowered.ToLowerInPlace();
            const StringView text(lowered.Data(), lowered.Length());

            DetectBot(text, info);
            DetectDevice(text, info);
            DetectOs(text, info);
            DetectBrowser(text, info);
            return info;
        }

    private:
        /// <summary>小写文本是否包含指定子串。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="token">小写子串（必须以 '\0' 结尾）。</param>
        /// <returns>包含时为 true。</returns>
        [[nodiscard]] static bool Contains(const StringView& text, const char* token)
        {
            return text.IndexOf(StringView(token)) != StringView::NPos;
        }

        /// <summary>从某个 Name/x.y.z 标记之后提取版本，最多保留三段并把下划线归一为点。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="token">标记本身，例如 "chrome/" 或 "windows nt "。</param>
        /// <returns>版本字符串；标记缺失或其后没有数字时为 "Unknown"。</returns>
        [[nodiscard]] static String ExtractVersionFrom(const StringView& text, const StringView& token)
        {
            const SizeType pos = text.IndexOf(token);
            if (pos == StringView::NPos)
            {
                return String("Unknown");
            }

            const SizeType begin = pos + token.Length();
            const SizeType length = text.Length();
            SizeType end = begin;
            SizeType separators = 0;
            while (end < length)
            {
                const char current = text[end];
                if (current >= '0' && current <= '9')
                {
                    ++end;
                    continue;
                }
                if ((current == '.' || current == '_') && separators < 2)
                {
                    ++separators;
                    ++end;
                    continue;
                }
                break;
            }

            // 去掉尾部分隔符（例如 "120." 或 "10_"），避免产出空段。
            while (end > begin && (text[end - 1] == '.' || text[end - 1] == '_'))
            {
                --end;
            }
            if (end == begin)
            {
                return String("Unknown");
            }

            String version(text.SubView(begin, end - begin));
            const SizeType versionLength = version.Length();
            for (SizeType i = 0; i < versionLength; ++i)
            {
                if (version[i] == '_')
                {
                    version[i] = '.';
                }
            }
            return version;
        }

        /// <summary>按优先级尝试多个版本标记，返回第一个能提取出数字版本的结果。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="first">首选标记。</param>
        /// <param name="second">次选标记，可为 nullptr。</param>
        /// <param name="third">末选标记，可为 nullptr。</param>
        /// <returns>版本字符串；全部失败时为 "Unknown"。</returns>
        [[nodiscard]] static String ExtractVersion(const StringView& text,
                                                   const char* first,
                                                   const char* second = nullptr,
                                                   const char* third = nullptr)
        {
            const char* tokens[3] = { first, second, third };
            for (SizeType i = 0; i < 3; ++i)
            {
                if (tokens[i] == nullptr)
                {
                    continue;
                }
                String version = ExtractVersionFrom(text, StringView(tokens[i]));
                if (version != "Unknown")
                {
                    return version;
                }
            }
            return String("Unknown");
        }

        /// <summary>扫描爬虫关键词并设置 IsBot。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="info">待填充的解析结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void DetectBot(const StringView& text, UserAgentInfo& info)
        {
            if (Contains(text, "bot") || Contains(text, "crawler") ||
                Contains(text, "spider") || Contains(text, "slurp"))
            {
                info.IsBot = true;
            }
        }

        /// <summary>扫描设备关键词并设置 Device。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="info">待填充的解析结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void DetectDevice(const StringView& text, UserAgentInfo& info)
        {
            if (Contains(text, "iphone"))
            {
                info.Device = "iPhone";
            }
            else if (Contains(text, "ipad"))
            {
                info.Device = "iPad";
            }
            else if (Contains(text, "android"))
            {
                info.Device = "Android";
            }
        }

        /// <summary>扫描操作系统标记并设置 Os / OsVersion。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="info">待填充的解析结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <remarks>iOS 与 Android 先于 macOS / Linux 判定，因为其 UA 同时含 "Mac OS X" / "Linux"。</remarks>
        static void DetectOs(const StringView& text, UserAgentInfo& info)
        {
            if (Contains(text, "iphone") || Contains(text, "ipad") || Contains(text, "ipod"))
            {
                info.Os = "iOS";
                info.OsVersion = ExtractVersion(text, "iphone os ", "cpu os ");
                return;
            }

            if (Contains(text, "android"))
            {
                info.Os = "Android";
                info.OsVersion = ExtractVersion(text, "android ");
                return;
            }

            if (Contains(text, "windows nt 11") || Contains(text, "windows 11"))
            {
                info.Os = "Windows 11";
                info.OsVersion = ExtractVersion(text, "windows nt ", "windows ");
                return;
            }

            if (Contains(text, "windows nt 10") || Contains(text, "windows 10"))
            {
                info.Os = "Windows 10";
                info.OsVersion = ExtractVersion(text, "windows nt ", "windows ");
                return;
            }

            if (Contains(text, "windows"))
            {
                info.Os = "Windows";
                info.OsVersion = ExtractVersion(text, "windows nt ", "windows ");
                return;
            }

            if (Contains(text, "mac os x") || Contains(text, "macintosh"))
            {
                info.Os = "macOS";
                info.OsVersion = ExtractVersion(text, "mac os x ");
                return;
            }

            if (Contains(text, "linux") || Contains(text, "x11"))
            {
                info.Os = "Linux";
            }
        }

        /// <summary>扫描浏览器标记并设置 Browser / BrowserVersion。</summary>
        /// <param name="text">已转为小写的待扫描文本。</param>
        /// <param name="info">待填充的解析结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <remarks>
        /// Opera 与 Edge 的 UA 内嵌 "Chrome/"，故先于 Chrome 判定；
        /// Safari 的 UA 也可能被其他浏览器携带 "Safari/"，故最后判定，
        /// 且优先使用 "Version/" 作为浏览器版本来源。
        /// </remarks>
        static void DetectBrowser(const StringView& text, UserAgentInfo& info)
        {
            if (Contains(text, "opr/") || Contains(text, "opera/"))
            {
                info.Browser = "Opera";
                info.BrowserVersion = ExtractVersion(text, "opr/", "opera/");
                return;
            }

            if (Contains(text, "edg/") || Contains(text, "edgios/") || Contains(text, "edge/"))
            {
                info.Browser = "Edge";
                info.BrowserVersion = ExtractVersion(text, "edg/", "edgios/", "edge/");
                return;
            }

            if (Contains(text, "chrome/") || Contains(text, "crios/"))
            {
                info.Browser = "Chrome";
                info.BrowserVersion = ExtractVersion(text, "chrome/", "crios/");
                return;
            }

            if (Contains(text, "firefox/") || Contains(text, "fxios/"))
            {
                info.Browser = "Firefox";
                info.BrowserVersion = ExtractVersion(text, "firefox/", "fxios/");
                return;
            }

            if (Contains(text, "safari/"))
            {
                info.Browser = "Safari";
                info.BrowserVersion = ExtractVersion(text, "version/", "safari/");
            }
        }
    };
}
