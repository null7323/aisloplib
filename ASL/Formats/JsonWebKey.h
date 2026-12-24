// ASL/Formats/JsonWebKey.h
// JSON Web Key / JWK Set
#ifndef ASL_FORMATS_JSONWEBKEY_H
#define ASL_FORMATS_JSONWEBKEY_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>单个 JWK。</summary>
    struct JsonWebKey
    {
        /// <summary>密钥类型（kty）。</summary>
        String KeyType;
        /// <summary>用途（use）。</summary>
        String Use;
        /// <summary>算法（alg）。</summary>
        String Algorithm;
        /// <summary>密钥 ID（kid）。</summary>
        String KeyId;
        /// <summary>曲线（crv，EC 密钥）。</summary>
        String Curve;
        /// <summary>RSA 模数 / EC x 坐标（n / x）。</summary>
        String ModulusOrX;
        /// <summary>RSA 指数 / EC y 坐标（e / y）。</summary>
        String ExponentOrY;
    };

    /// <summary>JWK 解析器。</summary>
    class JsonWebKeyParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonWebKeyParser() = delete;
        /// <summary>解析单个 JWK 对象文本。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="key">输出密钥。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, JsonWebKey& key, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {}, error))
            {
                return false;
            }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsObject())
            {
                if (error != nullptr) { *error = String("JWK 必须是对象"); }
                return false;
            }
            JsonWebKey parsed;
            Fill(root, "kty", parsed.KeyType);
            Fill(root, "use", parsed.Use);
            Fill(root, "alg", parsed.Algorithm);
            Fill(root, "kid", parsed.KeyId);
            Fill(root, "crv", parsed.Curve);
            Fill(root, "n", parsed.ModulusOrX);
            Fill(root, "e", parsed.ExponentOrY);
            if (parsed.ModulusOrX.IsEmpty())
            {
                Fill(root, "x", parsed.ModulusOrX);
                Fill(root, "y", parsed.ExponentOrY);
            }
            if (parsed.KeyType.IsEmpty())
            {
                if (error != nullptr) { *error = String("缺少 kty"); }
                return false;
            }
            key = std::move(parsed);
            return true;
        }
        /// <summary>解析 JWK Set（{"keys":[...]}）。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="keys">输出密钥列表（先清空）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseSet(StringView text, Collections::List<JsonWebKey>& keys,
                             String* error = nullptr)
        {
            keys.Clear();
            keys.Reserve(text.Length());
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {}, error))
            {
                return false;
            }
            const Serialization::JsonElement root = document.RootElement();
            Serialization::JsonElement list;
            if (!root.TryGetProperty("keys", list) || !list.IsArray())
            {
                if (error != nullptr) { *error = String("缺少 keys 数组"); }
                return false;
            }
            const Collections::List<Serialization::JsonElement> elements = list.EnumerateArray();
            for (SizeType index = 0; index < elements.Count(); ++index)
            {
                JsonWebKey key;
                Fill(elements[index], "kty", key.KeyType);
                Fill(elements[index], "use", key.Use);
                Fill(elements[index], "alg", key.Algorithm);
                Fill(elements[index], "kid", key.KeyId);
                Fill(elements[index], "crv", key.Curve);
                Fill(elements[index], "n", key.ModulusOrX);
                Fill(elements[index], "e", key.ExponentOrY);
                if (key.ModulusOrX.IsEmpty())
                {
                    Fill(elements[index], "x", key.ModulusOrX);
                    Fill(elements[index], "y", key.ExponentOrY);
                }
                if (key.KeyType.IsEmpty()) { continue; }
                keys.PushBack(std::move(key));
            }
            return true;
        }
        /// <summary>按键 ID 查找。</summary>
        /// <param name="keys">密钥列表。</param>
        /// <param name="keyId">密钥 ID。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const JsonWebKey* FindById(const Collections::List<JsonWebKey>& keys,
                                                        StringView keyId)
        {
            for (SizeType index = 0; index < keys.Count(); ++index)
            {
                if (keys[index].KeyId == String(keyId)) { return &keys[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>读取字符串属性。</summary>
        /// <param name="element">对象元素。</param>
        /// <param name="name">属性名。</param>
        /// <param name="target">输出字符串。</param>
        static void Fill(const Serialization::JsonElement& element, const char* name, String& target)
        {
            Serialization::JsonElement value;
            if (element.TryGetProperty(name, value) && value.IsString())
            {
                target = value.GetString();
            }
        }
    };
}
#endif  // ASL_FORMATS_JSONWEBKEY_H
