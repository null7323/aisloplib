// ASL/Formats/WwwAuthenticateHeader.h
// WWW-Authenticate 响应头
#ifndef ASL_FORMATS_WWWAUTHENTICATEHEADER_H
#define ASL_FORMATS_WWWAUTHENTICATEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WWW-Authenticate 头字段。</summary>
    struct WwwAuthenticateHeaderInfo
    {
        /// <summary>认证方案（Basic / Bearer / Digest / Negotiate）。</summary>
        String Scheme;
        /// <summary>realm 参数；未给出为空串。</summary>
        String Realm;
        /// <summary>nonce 参数（Digest 用）。</summary>
        String Nonce;
        /// <summary>error 参数（Bearer 用）。</summary>
        String Error;
    };

    /// <summary>WWW-Authenticate 头解析器。</summary>
    /// <remarks>
    /// 头值形如 Bearer realm="api", error="invalid_token"。第一个词是认证方案，
    /// 之后是逗号分隔的 auth-param；参数值可能带双引号也可能不带。
    /// 本解析器只处理第一个挑战，不处理逗号分隔的多方案。
    /// </remarks>
    class WwwAuthenticateHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WwwAuthenticateHeader() = delete;

        /// <summary>解析 WWW-Authenticate 头。</summary>
        /// <param name="header">头值。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>能取出非空方案返回 true。</returns>
        static bool Parse(StringView header, WwwAuthenticateHeaderInfo& info)
        {
            const StringView text = header.Trim();
            if (text.IsEmpty()) { return false; }
            const SizeType space = text.IndexOf(' ');
            const StringView scheme = space == StringView::NPos ? text : text.SubString(0, space);
            if (scheme.IsEmpty()) { return false; }
            const StringView parameters = space == StringView::NPos ? StringView() : text.SubString(space + 1);
            WwwAuthenticateHeaderInfo result;
            result.Scheme = String(scheme);
            result.Realm = ParameterValue(parameters, "realm");
            result.Nonce = ParameterValue(parameters, "nonce");
            result.Error = ParameterValue(parameters, "error");
            info = std::move(result);
            return true;
        }

        /// <summary>判断方案是否是常见认证方案。</summary>
        /// <param name="scheme">方案名。</param>
        /// <returns>Basic / Bearer / Digest / Negotiate 之一返回 true。</returns>
        static bool IsKnownScheme(StringView scheme)
        {
            const String lowered = String(scheme).ToLowerInvariant();
            return lowered == String("basic") || lowered == String("bearer")
                || lowered == String("digest") || lowered == String("negotiate");
        }

    private:
        /// <summary>读取一个 auth-param 的值。</summary>
        /// <param name="parameters">参数区。</param>
        /// <param name="name">小写参数名。</param>
        /// <returns>参数值；缺失返回空串。</returns>
        static String ParameterValue(StringView parameters, StringView name)
        {
            const String lowered = String(parameters).ToLowerInvariant();
            const StringView haystack = lowered.View();
            const SizeType position = haystack.IndexOf(name);
            if (position == StringView::NPos) { return String(); }
            const SizeType equals = haystack.IndexOf('=', position + name.Length());
            if (equals == StringView::NPos) { return String(); }
            const StringView rest = parameters.SubString(equals + 1).Trim();
            if (!rest.IsEmpty() && rest.Data()[0] == '"')
            {
                const SizeType close = rest.IndexOf('"', 1);
                return String(close == StringView::NPos ? rest.SubString(1) : rest.SubString(1, close - 1));
            }
            const SizeType comma = rest.IndexOf(',');
            return String((comma == StringView::NPos ? rest : rest.SubString(0, comma)).Trim());
        }
    };
}
#endif  // ASL_FORMATS_WWWAUTHENTICATEHEADER_H
