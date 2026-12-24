// ASL/Formats/ManifestJar.h
// JAR / JAR 清单（MANIFEST.MF）
#ifndef ASL_FORMATS_MANIFESTJAR_H
#define ASL_FORMATS_MANIFESTJAR_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>清单属性。</summary>
    struct ManifestAttribute
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>属性值（已拼接续行）。</summary>
        String Value;
    };

    /// <summary>MANIFEST.MF 解析器。</summary>
    class ManifestJar final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ManifestJar() = delete;
        /// <summary>解析清单文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="attributes">输出属性列表（先清空）。</param>
        /// <returns>解析到的属性数。</returns>
        static SizeType Parse(StringView text, Collections::List<ManifestAttribute>& attributes)
        {
            attributes.Clear();
            attributes.Reserve(text.Length());
            ManifestAttribute pending;
            bool hasPending = false;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (line.Length() == 0)
                {
                    if (hasPending)
                    {
                        attributes.PushBack(std::move(pending));
                        pending = ManifestAttribute();
                        hasPending = false;
                    }
                    continue;
                }
                if (line.Data()[0] == ' ' && hasPending)
                {
                    pending.Value.Append(line.SubString(1));
                    continue;
                }
                if (hasPending)
                {
                    attributes.PushBack(std::move(pending));
                    hasPending = false;
                }
                SizeType colon = 0;
                while (colon < line.Length() && line.Data()[colon] != ':') { ++colon; }
                if (colon >= line.Length()) { continue; }
                pending.Name = line.SubString(0, colon).Trim().ToString();
                SizeType valueBegin = colon + 1;
                while (valueBegin < line.Length() && line.Data()[valueBegin] == ' ') { ++valueBegin; }
                pending.Value = line.SubString(valueBegin).Trim().ToString();
                hasPending = true;
            }
            if (hasPending) { attributes.PushBack(std::move(pending)); }
            return attributes.Count();
        }
        /// <summary>按名称查找属性值。</summary>
        /// <param name="attributes">属性列表。</param>
        /// <param name="name">属性名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Find(const Collections::List<ManifestAttribute>& attributes,
                                       StringView name, String& value)
        {
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                if (attributes[index].Name == String(name))
                {
                    value = attributes[index].Value;
                    return true;
                }
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_MANIFESTJAR_H
