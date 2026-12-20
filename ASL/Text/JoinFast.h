// ============================================================================
//  ASL/Text/JoinFast.h
//  字符串视图连接快速路径：预计算总长 + 单次预留 + 可选引用包装
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  拼接 CSV 行、URL 查询串与日志字段常把多个 StringView 用分隔符连接。
//  逐个使用 operator+ 会构造中间字符串并多次扩容；本文件先精确计算总
//  长度一次预留，再按"元素 + 分隔符"顺序写入，并提供总长估算与每项
//  加引号并双写引号的 JoinQuoted。
// ============================================================================
#ifndef ASL_TEXT_JOINFAST_H
#define ASL_TEXT_JOINFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>多个字符串视图的分隔连接工具。</summary>
    class JoinFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JoinFast() = delete;

        /// <summary>计算连接后的精确字节数。</summary>
        /// <param name="items">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="separator">元素间分隔符。</param>
        /// <returns>连接结果字节数；元素为空或 items 为空指针时返回 0。</returns>
        [[nodiscard]] static SizeType TotalLength(const StringView* items,
                                                    SizeType count,
                                                    StringView separator) noexcept
        {
            if (items == nullptr || count == 0) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += items[i].Length(); }
            total += separator.Length() * (count - 1);
            return total;
        }

        /// <summary>把元素数组按分隔符连接并写出。</summary>
        /// <param name="items">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="separator">元素间分隔符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Join(const StringView* items, SizeType count,
                                            StringView separator, String& output)
        {
            output.Clear();
            if (items == nullptr || count == 0) { return 0; }
            output.Reserve(TotalLength(items, count, separator));
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    for (SizeType j = 0; j < separator.Length(); ++j)
                    {
                        output.PushBack(separator[j]);
                    }
                }
                const StringView item = items[i];
                for (SizeType j = 0; j < item.Length(); ++j)
                {
                    output.PushBack(item[j]);
                }
            }
            return output.Length();
        }

        /// <summary>每项加引用符并双写内部引用符后连接（CSV 风格）。</summary>
        /// <param name="items">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="separator">元素间分隔符。</param>
        /// <param name="quote">引用字符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType JoinQuoted(const StringView* items,
                                                   SizeType count,
                                                   StringView separator,
                                                   char quote, String& output)
        {
            output.Clear();
            if (items == nullptr || count == 0) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    for (SizeType j = 0; j < separator.Length(); ++j)
                    {
                        output.PushBack(separator[j]);
                    }
                }
                output.PushBack(quote);
                const StringView item = items[i];
                for (SizeType j = 0; j < item.Length(); ++j)
                {
                    if (item[j] == quote) { output.PushBack(quote); }
                    output.PushBack(item[j]);
                }
                output.PushBack(quote);
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_JOINFAST_H
