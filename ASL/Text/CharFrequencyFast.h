// ============================================================================
//  ASL/Text/CharFrequencyFast.h
//  ASCII 字节频率统计快速路径：单遍累计 256 项直方图与分类计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  文本画像、字符熵估算与编码检测常需要一次扫描得到每个字节出现次数。
//  逐项调用 Count/Contains 会重复扫描；本文件在一个循环内累加 256 项表，
//  同时给出非零项数、最高频字节以及字母/数字/空白分类计数，分配为零。
// ============================================================================
#ifndef ASL_TEXT_CHARFREQUENCYFAST_H
#define ASL_TEXT_CHARFREQUENCYFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 字节频率与字符分类统计工具。</summary>
    class CharFrequencyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CharFrequencyFast() = delete;

        /// <summary>统计每个字节出现次数，并返回不同字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="counts">调用方提供的 256 项数组，调用前清零后累加。</param>
        /// <returns>非零计数项数；counts 为空指针时返回 0。</returns>
        [[nodiscard]] static SizeType Count(StringView text, SizeType* counts) noexcept
        {
            if (counts == nullptr) { return 0; }
            for (SizeType i = 0; i < 256; ++i) { counts[i] = 0; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                ++counts[static_cast<unsigned char>(text[i])];
            }
            SizeType distinct = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (counts[i] != 0) { ++distinct; }
            }
            return distinct;
        }

        /// <summary>统计文本中不同字节的种数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>不同字节数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType Distinct(StringView text) noexcept
        {
            bool seen[256] = {};
            SizeType distinct = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char value = static_cast<unsigned char>(text[i]);
                if (!seen[value])
                {
                    seen[value] = true;
                    ++distinct;
                }
            }
            return distinct;
        }

        /// <summary>查找出现次数最多的字节，并列时取字节值较小者。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="byteValue">成功时写入最高频字节值，失败保持不变。</param>
        /// <returns>最高频字节出现次数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType MaxByte(StringView text, UInt32& byteValue) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType counts[256] = {};
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                ++counts[static_cast<unsigned char>(text[i])];
            }
            SizeType best = 0;
            UInt32 bestValue = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (counts[i] > best)
                {
                    best = counts[i];
                    bestValue = static_cast<UInt32>(i);
                }
            }
            byteValue = bestValue;
            return best;
        }

        /// <summary>统计 ASCII 字母（A-Z、a-z）个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>字母字节数。</returns>
        [[nodiscard]] static SizeType LetterCount(StringView text) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 数字（0-9）个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>数字字节数。</returns>
        [[nodiscard]] static SizeType DigitCount(StringView text) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch >= '0' && ch <= '9') { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 空白（空格、制表、回车、换行、换页、垂直制表）个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>空白字节数。</returns>
        [[nodiscard]] static SizeType WhitespaceCount(StringView text) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
                    ch == '\f' || ch == '\v')
                {
                    ++total;
                }
            }
            return total;
        }

        /// <summary>统计指定字节出现次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">待统计字节。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountChar(StringView text, char value) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == value) { ++total; }
            }
            return total;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_CHARFREQUENCYFAST_H
