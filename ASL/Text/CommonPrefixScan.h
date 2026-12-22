// ASL/Text/CommonPrefixScan.h
// 公共前缀长度
#ifndef ASL_TEXT_COMMONPREFIXSCAN_H
#define ASL_TEXT_COMMONPREFIXSCAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>文本公共前缀长度（按 8 字节块跳过相同段）。</summary>
    /// <remarks>
    /// 前缀往往很长（路径、键名、日志行），按机器字比较可减少比较次数；
    /// 尾部不足一个字时退回逐字节比较，避免越界读。
    /// </remarks>
    class CommonPrefixScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CommonPrefixScan() = delete;
        /// <summary>求两个文本的公共前缀长度。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>公共前缀字节数。</returns>
        [[nodiscard]] static SizeType Length(StringView left, StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length() ? left.Length() : right.Length();
            SizeType index = 0;
            while (index + 8 <= limit)
            {
                if (ReadWord(left.Data() + index) != ReadWord(right.Data() + index)) { break; }
                index += 8;
            }
            while (index < limit && left.Data()[index] == right.Data()[index]) { ++index; }
            return index;
        }
        /// <summary>判断一个文本是否为另一个的前缀。</summary>
        /// <param name="prefix">候选前缀。</param>
        /// <param name="text">完整文本。</param>
        /// <returns>是前缀返回 true。</returns>
        [[nodiscard]] static bool IsPrefix(StringView prefix, StringView text) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            return Length(prefix, text) == prefix.Length();
        }
        /// <summary>对一组文本求公共前缀长度。</summary>
        /// <param name="items">文本数组。</param>
        /// <param name="count">文本个数。</param>
        /// <returns>全部文本的公共前缀长度；空数组返回 0。</returns>
        [[nodiscard]] static SizeType All(const StringView* items, SizeType count) noexcept
        {
            if (items == nullptr || count == 0) { return 0; }
            SizeType best = items[0].Length();
            for (SizeType i = 1; i < count; ++i)
            {
                best = Length(items[0].SubString(0, best), items[i]);
                if (best == 0) { break; }
            }
            return best;
        }
        /// <summary>去掉公共前缀后的剩余部分。</summary>
        /// <param name="text">文本。</param>
        /// <returns>剩余视图。</returns>
        [[nodiscard]] static StringView StripPrefix(StringView text, StringView prefix) noexcept
        {
            return text.SubString(Length(text, prefix));
        }
    private:
        /// <summary>按小端读 8 字节。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 ReadWord(const char* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i)
            {
                value = (value << 8) | static_cast<Byte>(source[i]);
            }
            return value;
        }
    };
}
#endif  // ASL_TEXT_COMMONPREFIXSCAN_H
