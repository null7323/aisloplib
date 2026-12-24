// ASL/Net/HeaderMapKernels.h
// HTTP 头名大小写不敏感查找内核
#ifndef ASL_NET_HEADERMAPKERNELS_H
#define ASL_NET_HEADERMAPKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 头名大小写不敏感查找内核内核。</summary>
    class HeaderMapKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderMapKernels() = delete;
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="a">第一段文本。</param>
        /// <param name="b">第二段文本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView a, StringView b) noexcept
        {
            if (a.Length() != b.Length()) { return false; }
            const SizeType aLength = a.Length();
            for (SizeType i = 0; i < aLength; ++i)
            {
                char x = a[i], y = b[i];
                if (x >= 'A' && x <= 'Z') { x = static_cast<char>(x - 'A' + 'a'); }
                if (y >= 'A' && y <= 'Z') { y = static_cast<char>(y - 'A' + 'a'); }
                if (x != y) { return false; }
            }
            return true;
        }
        /// <summary>查找首个匹配的头值。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="values">头值数组。</param>
        /// <param name="count">头数量。</param>
        /// <param name="key">目标头名。</param>
        /// <param name="output">输出头值（先清空）。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Find(const StringView* names, const StringView* values, SizeType count, StringView key, String& output)
        {
            output.Clear();
            output.Reserve(key.Length());
            for (SizeType i = 0; i < count; ++i)
            {
                if (EqualsIgnoreCase(names[i], key))
                {
                    for (SizeType j = 0; j < values[i].Length(); ++j) { output.PushBack(values[i][j]); }
                    return true;
                }
            }
            return false;
        }
        /// <summary>统计同名头出现次数。</summary>
        /// <param name="names">头名数组。</param>
        /// <param name="count">头数量。</param>
        /// <param name="key">目标头名。</param>
        /// <returns>命中次数。</returns>
        [[nodiscard]] static SizeType Count(const StringView* names, SizeType count, StringView key) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (EqualsIgnoreCase(names[i], key)) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_NET_HEADERMAPKERNELS_H
