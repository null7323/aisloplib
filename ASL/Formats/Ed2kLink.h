// ASL/Formats/Ed2kLink.h
// eDonkey2000 ed2k:// 文件链接
#ifndef ASL_FORMATS_ED2KLINK_H
#define ASL_FORMATS_ED2KLINK_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ed2k 链接字段。</summary>
    struct Ed2kLinkInfo
    {
        /// <summary>文件名（原样，未做百分号解码）。</summary>
        String FileName;
        /// <summary>文件字节数。</summary>
        UInt64 Size = 0;
        /// <summary>MD4 哈希文本（32 个十六进制字符）。</summary>
        String Hash;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>ed2k 链接解析器。</summary>
    /// <remarks>
    /// 格式为 ed2k://|file|name|size|hash|/，字段用竖线包裹且以 "/" 收尾。
    /// 文件名里若出现竖线会多切出字段，此类链接直接判为非法。
    /// </remarks>
    class Ed2kLink final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ed2kLink() = delete;

        /// <summary>MD4 哈希文本长度。</summary>
        static constexpr SizeType HashLength = 32;

        /// <summary>解析 ed2k 文件链接。</summary>
        /// <param name="link">链接文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView link, Ed2kLinkInfo& info)
        {
            const StringView prefix("ed2k://|file|");
            if (!link.StartsWith(prefix)) { return false; }
            const StringView rest = link.SubString(prefix.Length());
            if (rest.IsEmpty() || rest.Data()[rest.Length() - 1] != '/') { return false; }
            const Collections::List<StringView> fields = rest.Split('|');
            if (fields.Count() != 4) { return false; }
            if (fields[3].Length() != 1 || fields[3].Data()[0] != '/') { return false; }
            if (fields[0].IsEmpty() || fields[1].IsEmpty()) { return false; }
            if (!IsMd4Hex(fields[2])) { return false; }
            Ed2kLinkInfo result;
            result.FileName = String(fields[0]);
            result.Size = ToUInt64(fields[1]);
            result.Hash = String(fields[2]);
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>校验是否是 32 位十六进制 MD4 文本。</summary>
        /// <param name="text">文本。</param>
        /// <returns>长度与字符集都合法返回 true。</returns>
        static bool IsMd4Hex(StringView text) noexcept
        {
            if (text.Length() != HashLength) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                const bool digit = ch >= '0' && ch <= '9';
                const bool lower = ch >= 'a' && ch <= 'f';
                const bool upper = ch >= 'A' && ch <= 'F';
                if (!digit && !lower && !upper) { return false; }
            }
            return true;
        }

    private:
        /// <summary>解析十进制无符号整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值；遇到非数字停止。</returns>
        static UInt64 ToUInt64(StringView text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { break; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ED2KLINK_H
