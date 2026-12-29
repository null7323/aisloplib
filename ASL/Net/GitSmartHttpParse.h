// ASL/Net/GitSmartHttpParse.h
// Git Smart HTTP 服务路径识别工具
#ifndef ASL_NET_GITSMARTHTTPPARSE_H
#define ASL_NET_GITSMARTHTTPPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "UrlEmailParse.h"
namespace ASL::Net
{
    /// <summary>Git Smart HTTP 服务路径识别工具。</summary>
    class GitSmartHttpParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        GitSmartHttpParse() = delete;

        /// <summary>判断是否为 info/refs 服务发现路径。</summary>
        /// <param name="path">请求路径。</param>
        /// <returns>是 info/refs 返回 true。</returns>
        [[nodiscard]] static bool IsInfoRefs(StringView path) noexcept
        {
            return path == StringView("/info/refs") || path.EndsWith(StringView("/info/refs"));
        }

        /// <summary>判断是否为 git-upload-pack 路径。</summary>
        /// <param name="path">请求路径。</param>
        /// <returns>是上传包路径返回 true。</returns>
        [[nodiscard]] static bool IsUploadPack(StringView path) noexcept
        {
            return path.EndsWith(StringView("/git-upload-pack")) || path == StringView("/git-upload-pack");
        }

        /// <summary>判断是否为 git-receive-pack 路径。</summary>
        /// <param name="path">请求路径。</param>
        /// <returns>是接收包路径返回 true。</returns>
        [[nodiscard]] static bool IsReceivePack(StringView path) noexcept
        {
            return path.EndsWith(StringView("/git-receive-pack")) || path == StringView("/git-receive-pack");
        }

        /// <summary>从 info/refs 查询串提取 service 参数。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>服务名视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView ServiceFromQuery(StringView query) noexcept
        {
            return UrlEmailParse::ExtractParam(query, StringView("service"));
        }

        /// <summary>返回 Git Smart HTTP 对应的 Content-Type。</summary>
        /// <param name="service">git-upload-pack 或 git-receive-pack。</param>
        /// <returns>Content-Type 头值。</returns>
        [[nodiscard]] static String ContentType(StringView service) noexcept
        {
            if (service == StringView("git-upload-pack")) { return String("application/x-git-upload-pack-advertisement"); }
            if (service == StringView("git-receive-pack")) { return String("application/x-git-receive-pack-advertisement"); }
            return String("application/x-git-upload-pack-request");
        }

    };
}
#endif  // ASL_NET_GITSMARTHTTPPARSE_H
