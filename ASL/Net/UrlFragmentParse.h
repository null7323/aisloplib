// ASL/Net/UrlFragmentParse.h
// URI 片段解析与剔除工具
#ifndef ASL_NET_URLFRAGMENTPARSE_H
#define ASL_NET_URLFRAGMENTPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>URI 片段解析与剔除工具。</summary>
    class UrlFragmentParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        UrlFragmentParse() = delete;

        /// <summary>提取 URI 中井号后的片段视图。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>片段视图；无片段返回空视图。</returns>
        [[nodiscard]] static StringView Extract(StringView uri) noexcept
        {
            const SizeType hash = uri.IndexOf('#');
            if (hash == InvalidIndex) { return StringView(); }
            return uri.SubView(hash + 1);
        }

        /// <summary>返回去掉片段部分的 URI 文本。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>不含片段的 URI。</returns>
        [[nodiscard]] static String Strip(StringView uri) noexcept
        {
            const SizeType hash = uri.IndexOf('#');
            if (hash == InvalidIndex) { return String(uri.Data(), uri.Length()); }
            return String(uri.SubView(0, hash));
        }

        /// <summary>在查询样式的片段中按键取值。</summary>
        /// <param name="fragment">片段文本。</param>
        /// <param name="key">参数名。</param>
        /// <returns>参数值视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView KeyValue(StringView fragment, StringView key) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= fragment.Length(); ++i)
            {
                if (i != fragment.Length() && fragment[i] != '&') { continue; }
                const StringView part = fragment.SubView(start, i - start);
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && part.SubView(0, eq) == key) { return part.SubView(eq + 1); }
                start = i + 1;
            }
            return StringView();
        }

        /// <summary>统计片段中的参数个数。</summary>
        /// <param name="fragment">片段文本。</param>
        /// <returns>参数个数。</returns>
        [[nodiscard]] static SizeType ParamCount(StringView fragment) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= fragment.Length(); ++i)
            {
                if (i != fragment.Length() && fragment[i] != '&') { continue; }
                if (i > start) { ++count; }
                start = i + 1;
            }
            return count;
        }

        /// <summary>判断 URI 是否含非空片段。</summary>
        /// <param name="uri">完整 URI。</param>
        /// <returns>含非空片段返回 true。</returns>
        [[nodiscard]] static bool HasFragment(StringView uri) noexcept
        {
            return !Extract(uri).IsEmpty();
        }

    };
}
#endif  // ASL_NET_URLFRAGMENTPARSE_H
