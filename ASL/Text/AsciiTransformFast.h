// ============================================================================
//  ASL/Text/AsciiTransformFast.h
//  ASCII 大小写变换快速路径：原地翻转 / 生成新串，返回实际改动计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  键名归一化、协议头折叠与命令行选项处理经常需要对整段 ASCII 做大小写
//  变换。逐字符拼接构造新串在长文本下产生多余分配；本文件提供原地与
//  写出两种路径，单遍扫描并根据查找表范围判断是否改动，返回改动字节数
//  便于判断是否需要后续重排。
// ============================================================================
#ifndef ASL_TEXT_ASCIITRANSFORMFAST_H
#define ASL_TEXT_ASCIITRANSFORMFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 大小写与大小写互换工具。</summary>
    class AsciiTransformFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiTransformFast() = delete;

        /// <summary>原地把 ASCII 小写字母转为大写。</summary>
        /// <param name="data">可写字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>发生改变的字节个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType ToUpperInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 'a' && data[i] <= 'z')
                {
                    data[i] = static_cast<char>(data[i] - ('a' - 'A'));
                    ++changed;
                }
            }
            return changed;
        }

        /// <summary>原地把 ASCII 大写字母转为小写。</summary>
        /// <param name="data">可写字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>发生改变的字节个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType ToLowerInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 'A' && data[i] <= 'Z')
                {
                    data[i] = static_cast<char>(data[i] + ('a' - 'A'));
                    ++changed;
                }
            }
            return changed;
        }

        /// <summary>原地交换 ASCII 字母大小写（非字母不变）。</summary>
        /// <param name="data">可写字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>发生改变的字节个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType SwapCaseInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                char ch = data[i];
                if (ch >= 'a' && ch <= 'z') { data[i] = static_cast<char>(ch - 32); ++changed; }
                else if (ch >= 'A' && ch <= 'Z') { data[i] = static_cast<char>(ch + 32); ++changed; }
            }
            return changed;
        }

        /// <summary>把文本中的 ASCII 小写字母转为大写并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType ToUpper(StringView text, String& output)
        {
            output.Clear();
            output.Resize(text.Length());
            char* target = output.MutableData();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char ch = text[i];
                target[i] = (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 32) : ch;
            }
            return output.Length();
        }

        /// <summary>把文本中的 ASCII 大写字母转为小写并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType ToLower(StringView text, String& output)
        {
            output.Clear();
            output.Resize(text.Length());
            char* target = output.MutableData();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char ch = text[i];
                target[i] = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_ASCIITRANSFORMFAST_H
