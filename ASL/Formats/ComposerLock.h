// ASL/Formats/ComposerLock.h
// PHP 包管理器锁文件 composer.lock
#ifndef ASL_FORMATS_COMPOSERLOCK_H
#define ASL_FORMATS_COMPOSERLOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>composer.lock 摘要。</summary>
    struct ComposerLockFields
    {
        /// <summary>packages 数组里的条目数（按 name 字段计）。</summary>
        SizeType PackageCount = 0;
        /// <summary>packages-dev 数组里的条目数。</summary>
        SizeType DevPackageCount = 0;
        /// <summary>content-hash 的值。</summary>
        String ContentHash;
    };

    /// <summary>composer.lock 扫描器：以 packages-dev 键为界分别统计两侧的 name 字段。</summary>
    class ComposerLock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ComposerLock() = delete;
        /// <summary>扫描 composer.lock 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>packages 至少有一条且 content-hash 存在时返回 true。</returns>
        static bool Parse(StringView text, ComposerLockFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            const SizeType packagesHead = text.IndexOf(StringView("\"packages\""));
            if (packagesHead == StringView::NPos) { return false; }
            const SizeType devHead = text.IndexOf(StringView("\"packages-dev\""));
            const SizeType packagesEnd = (devHead == StringView::NPos) ? text.Length() : devHead;
            ComposerLockFields result;
            result.PackageCount = CountOccurrences(text.SubString(packagesHead, packagesEnd - packagesHead),
                                                   StringView("\"name\""));
            if (devHead != StringView::NPos)
            {
                result.DevPackageCount = CountOccurrences(text.SubString(devHead), StringView("\"name\""));
            }
            result.ContentHash = ReadStringAfter(text, StringView("\"content-hash\""));
            fields = std::move(result);
            return fields.PackageCount > 0 && !fields.ContentHash.IsEmpty();
        }
        /// <summary>判断是否有开发依赖。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>packages-dev 非空时返回 true。</returns>
        [[nodiscard]] static bool HasDevPackages(const ComposerLockFields& fields) noexcept
        {
            return fields.DevPackageCount > 0;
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
        /// <summary>读取键之后第一个字符串值。</summary>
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
#endif  // ASL_FORMATS_COMPOSERLOCK_H
