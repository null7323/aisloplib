// ASL/Formats/JwkKey.h
// JSON Web Key 关键字段
#ifndef ASL_FORMATS_JWKKEY_H
#define ASL_FORMATS_JWKKEY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JWK 字段。</summary>
    struct JwkKeyInfo
    {
        /// <summary>密钥类型（RSA、EC、oct、OKP）。</summary>
        String Kty;
        /// <summary>算法标识（如 RS256），可缺省。</summary>
        String Alg;
        /// <summary>密钥标识，可缺省。</summary>
        String Kid;
        /// <summary>是否解析成功。</summary>
        bool IsValid = false;
    };

    /// <summary>JWK 解析器。</summary>
    /// <remarks>
    /// 只做字符串扫描，不构建完整 JSON 语法树：对象须以 '{' 开头、'}' 结尾，且必须含
    /// "kty" 成员；"alg" 与 "kid" 缺失时保留空串。转义字符与嵌套对象不做特殊处理。
    /// </remarks>
    class JwkKey final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JwkKey() = delete;

        /// <summary>解析 JWK 对象。</summary>
        /// <param name="json">JSON 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>对象形态合法且含 kty 返回 true。</returns>
        static bool Parse(StringView json, JwkKeyInfo& info)
        {
            info = JwkKeyInfo();
            const StringView text = json.Trim();
            if (text.Length() < 2) { return false; }
            if (text.Data()[0] != '{' || text.Data()[text.Length() - 1] != '}') { return false; }
            String kty;
            if (!TryGetValue(text, StringView("kty"), kty)) { return false; }
            info.Kty = std::move(kty);
            String alg;
            if (TryGetValue(text, StringView("alg"), alg)) { info.Alg = std::move(alg); }
            String kid;
            if (TryGetValue(text, StringView("kid"), kid)) { info.Kid = std::move(kid); }
            info.IsValid = true;
            return true;
        }

        /// <summary>取出指定成员名的字符串值。</summary>
        /// <param name="json">JSON 文本。</param>
        /// <param name="key">成员名（不含引号）。</param>
        /// <param name="value">输出字符串值。</param>
        /// <returns>成员存在且值以双引号包裹返回 true。</returns>
        static bool TryGetValue(StringView json, StringView key, String& value)
        {
            if (key.IsEmpty()) { return false; }
            const SizeType quoted = key.Length() + 2;
            for (SizeType index = 0; index + quoted <= json.Length(); ++index)
            {
                if (json.Data()[index] != '"') { continue; }
                if (json.SubView(index + 1, key.Length()) != key) { continue; }
                if (json.Data()[index + quoted - 1] != '"') { continue; }
                SizeType cursor = json.IndexOf(':', index + quoted);
                if (cursor == StringView::NPos) { return false; }
                ++cursor;
                while (cursor < json.Length() && json.Data()[cursor] == ' ') { ++cursor; }
                if (cursor >= json.Length() || json.Data()[cursor] != '"') { return false; }
                const SizeType close = json.IndexOf('"', cursor + 1);
                if (close == StringView::NPos) { return false; }
                value = json.SubString(cursor + 1, close - cursor - 1).ToString();
                return true;
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_JWKKEY_H
