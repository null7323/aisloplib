// ============================================================================
//  ASL/Text/TrimSetFast.h
//  任意字符集合裁剪快速路径：256 项成员位图 + 零拷贝视图 / 原地收缩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  TrimFast 只处理 ASCII 空白。解析 CSV、路径、括号和引号时经常需要按
//  任意字符集合裁剪两端（如 "/ \t" 或 "\r\n"）。逐字符线性查找集合在
//  长串与多分隔符下成本高；本文件一次建立 256 项位图，之后每次判定
//  只有一次数组访问，并提供零分配视图与原地收缩两种返回形式。
// ============================================================================
#ifndef ASL_TEXT_TRIMSETFAST_H
#define ASL_TEXT_TRIMSETFAST_H

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Text
{
    /// <summary>按任意 ASCII 字符集合裁剪首尾的工具。</summary>
    class TrimSetFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimSetFast() = delete;

        /// <summary>建立 256 项字符集合位图（按字节值索引，1 表示属于集合）。</summary>
        /// <param name="chars">集合字符；重复字符只置位一次。</param>
        /// <param name="table">调用方提供的 256 字节可写位图，调用前覆盖写入。</param>
        static void BuildTable(StringView chars, UInt8* table) noexcept
        {
            if (table == nullptr) { return; }
            std::memset(table, 0, 256);
            for (SizeType i = 0; i < chars.Length(); ++i)
            {
                table[static_cast<unsigned char>(chars[i])] = 1;
            }
        }

        /// <summary>裁剪首尾属于集合的字节并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>裁剪后的视图；全部命中时为空视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text, StringView chars) noexcept
        {
            return TrimEnd(TrimStart(text, chars), chars);
        }

        /// <summary>裁剪首部属于集合的字节并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>首部不在集合内的起始视图。</returns>
        [[nodiscard]] static StringView TrimStart(StringView text,
                                                   StringView chars) noexcept
        {
            if (text.IsEmpty() || chars.IsEmpty()) { return text; }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType begin = 0;
            const SizeType length = text.Length();
            while (begin < length && table[static_cast<unsigned char>(text[begin])] != 0)
            {
                ++begin;
            }
            return StringView(text.Data() + begin, length - begin);
        }

        /// <summary>裁剪尾部属于集合的字节并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>尾部不在集合内的结束视图。</returns>
        [[nodiscard]] static StringView TrimEnd(StringView text,
                                                 StringView chars) noexcept
        {
            if (text.IsEmpty() || chars.IsEmpty()) { return text; }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType length = text.Length();
            while (length > 0 && table[static_cast<unsigned char>(text[length - 1])] != 0)
            {
                --length;
            }
            return StringView(text.Data(), length);
        }

        /// <summary>原地收缩可变缓冲区的首尾集合并返回收缩后的视图。</summary>
        /// <param name="data">可写字符缓冲。</param>
        /// <param name="length">有效字节数。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>指向原缓冲内部的收缩视图；不移动任何字节。</returns>
        [[nodiscard]] static StringView TrimInPlace(char* data, SizeType length,
                                                     StringView chars) noexcept
        {
            if (data == nullptr || length == 0) { return StringView(); }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType begin = 0;
            while (begin < length && table[static_cast<unsigned char>(data[begin])] != 0)
            {
                ++begin;
            }
            SizeType end = length;
            while (end > begin && table[static_cast<unsigned char>(data[end - 1])] != 0)
            {
                --end;
            }
            return StringView(data + begin, end - begin);
        }

        /// <summary>判断文本是否全部字节都属于集合（空文本返回 true）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">字符集合。</param>
        /// <returns>全部命中或文本为空返回 true。</returns>
        [[nodiscard]] static bool IsAllInSet(StringView text, StringView chars) noexcept
        {
            if (text.IsEmpty()) { return true; }
            if (chars.IsEmpty()) { return false; }
            UInt8 table[256];
            BuildTable(chars, table);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] == 0) { return false; }
            }
            return true;
        }

        /// <summary>统计文本中不属于集合的字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">字符集合。</param>
        /// <returns>不在集合内的字节个数。</returns>
        [[nodiscard]] static SizeType CountOutside(StringView text,
                                                    StringView chars) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType count = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] == 0) { ++count; }
            }
            return count;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_TRIMSETFAST_H
