// ASL/Formats/PkgConfigFile.h
// pkg-config .pc 文件
#ifndef ASL_FORMATS_PKGCONFIGFILE_H
#define ASL_FORMATS_PKGCONFIGFILE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>pkg-config 文件内容。</summary>
    struct PkgConfigFile
    {
        /// <summary>Name 字段。</summary>
        String Name;
        /// <summary>Description 字段。</summary>
        String Description;
        /// <summary>Version 字段。</summary>
        String Version;
        /// <summary>Requires 字段。</summary>
        String Requires;
        /// <summary>Libs 字段。</summary>
        String Libs;
        /// <summary>Cflags 字段。</summary>
        String Cflags;
        /// <summary>解析到的变量个数。</summary>
        SizeType VariableCount = 0;

        /// <summary>解析 .pc 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <returns>无论是否为空都返回解析结果。</returns>
        static PkgConfigFile Parse(StringView text)
        {
            PkgConfigFile result;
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
                StringView trimmed = line.Trim();
                if (trimmed.Length() == 0 || trimmed.Data()[0] == '#') { continue; }
                SizeType separator = 0;
                while (separator < trimmed.Length() && trimmed.Data()[separator] != ':'
                       && trimmed.Data()[separator] != '=')
                {
                    ++separator;
                }
                if (separator >= trimmed.Length()) { continue; }
                const String key = trimmed.SubString(0, separator).Trim().ToString();
                const String value = trimmed.SubString(separator + 1).Trim().ToString();
                ++result.VariableCount;
                if (key == String("Name")) { result.Name = value; }
                else if (key == String("Description")) { result.Description = value; }
                else if (key == String("Version")) { result.Version = value; }
                else if (key == String("Requires")) { result.Requires = value; }
                else if (key == String("Libs")) { result.Libs = value; }
                else if (key == String("Cflags")) { result.Cflags = value; }
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_PKGCONFIGFILE_H
