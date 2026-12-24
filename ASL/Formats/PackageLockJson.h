// ASL/Formats/PackageLockJson.h
// npm 锁文件 package-lock.json
#ifndef ASL_FORMATS_PACKAGELOCKJSON_H
#define ASL_FORMATS_PACKAGELOCKJSON_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>package-lock.json 摘要。</summary>
    struct PackageLockJsonFields
    {
        /// <summary>lockfileVersion 数值。</summary>
        Int64 LockfileVersion = 0;
        /// <summary>根包名称。</summary>
        String Name;
        /// <summary>包条目数（按 "node_modules/ 开头的键统计）。</summary>
        SizeType PackageCount = 0;
        /// <summary>是否出现 packages 对象。</summary>
        bool HasPackages = false;
    };

    /// <summary>package-lock.json 轻量扫描器：只取版本、名称与包条目数，不做完整 JSON 解析。</summary>
    class PackageLockJson final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PackageLockJson() = delete;
        /// <summary>扫描 package-lock.json 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>lockfileVersion 与 packages 都存在时返回 true。</returns>
        static bool Parse(StringView text, PackageLockJsonFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            PackageLockJsonFields result;
            result.LockfileVersion = ReadIntegerAfter(text, StringView("\"lockfileVersion\""));
            result.Name = ReadStringAfter(text, StringView("\"name\""));
            result.PackageCount = CountOccurrences(text, StringView("\"node_modules/"));
            result.HasPackages = text.Contains(StringView("\"packages\""));
            fields = std::move(result);
            return fields.LockfileVersion > 0 && fields.HasPackages;
        }
        /// <summary>判断锁文件是否 v2 及以上。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>lockfileVersion 大于等于 2 时返回 true。</returns>
        [[nodiscard]] static bool IsModern(const PackageLockJsonFields& fields) noexcept
        {
            return fields.LockfileVersion >= 2;
        }
        /// <summary>统计子串出现次数。</summary>
        /// <param name="text">被扫描文本。</param>
        /// <param name="pattern">目标子串。</param>
        /// <returns>不重叠的出现次数。</returns>
        static SizeType CountOccurrences(StringView text, StringView pattern) noexcept
        {
            if (pattern.IsEmpty()) { return 0; }
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType found = text.IndexOf(pattern, start);
                if (found == StringView::NPos) { break; }
                ++count;
                start = found + pattern.Length();
            }
            return count;
        }
    private:
        static Int64 ReadIntegerAfter(StringView text, StringView key) noexcept
        {
            const SizeType head = text.IndexOf(key);
            if (head == StringView::NPos) { return 0; }
            SizeType index = head + key.Length();
            while (index < text.Length() && (text[index] < '0' || text[index] > '9')) { ++index; }
            Int64 value = 0;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                value = value * 10 + static_cast<Int64>(text[index++] - '0');
            }
            return value;
        }
        static String ReadStringAfter(StringView text, StringView key)
        {
            const SizeType head = text.IndexOf(key);
            if (head == StringView::NPos) { return String(); }
            SizeType index = head + key.Length();
            while (index < text.Length() && text[index] != '"') { ++index; }
            if (index >= text.Length()) { return String(); }
            const SizeType close = text.IndexOf('"', index + 1);
            if (close == StringView::NPos) { return String(); }
            return String(text.SubString(index + 1, close - index - 1));
        }
    };
}
#endif  // ASL_FORMATS_PACKAGELOCKJSON_H
