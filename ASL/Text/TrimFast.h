// ============================================================================
//  ASL/Text/TrimFast.h
//  ASCII 空白裁剪查表：零分配视图裁剪 + 原地就地收缩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用 String::Trim() 会构造新 String（可能分配堆内存），而配置、日志与
//  协议解析中的裁剪结果通常只需要一个 StringView。本文件用 256 项查表把
//  空白判定降为一次内存访问，提供无分配的视图裁剪与原地长度收缩两种路径，
//  空白集合与 BasicStringView::Trim()（ASCII 空白）保持一致。
// ============================================================================
#ifndef ASL_TEXT_TRIMFAST_H
#define ASL_TEXT_TRIMFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 空白裁剪快速路径。</summary>
    class TrimFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimFast() = delete;

        /// <summary>返回 256 项空白标记表（空格、制表、换行、回车、垂直制表、换页、NUL）。</summary>
        /// <returns>只读表指针，下标为字节值。</returns>
        [[nodiscard]] static const UInt8* WhitespaceTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    values['\t'] = 1;
                    values['\n'] = 1;
                    values['\v'] = 1;
                    values['\f'] = 1;
                    values['\r'] = 1;
                    values[' '] = 1;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>判断单个字节是否为 ASCII 空白。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsWhite(char value) noexcept
        {
            return WhitespaceTable()[static_cast<unsigned char>(value)] != 0;
        }

        /// <summary>裁剪首尾 ASCII 空白并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图；全空白时为空视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            return TrimEnd(TrimStart(text));
        }

        /// <summary>裁剪首部 ASCII 空白并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首部非空白起始的视图。</returns>
        [[nodiscard]] static StringView TrimStart(StringView text) noexcept
        {
            const UInt8* table = WhitespaceTable();
            SizeType begin = 0;
            const SizeType length = text.Length();
            while (begin < length && table[static_cast<unsigned char>(text[begin])] != 0)
            {
                ++begin;
            }
            return StringView(text.Data() + begin, length - begin);
        }

        /// <summary>裁剪尾部 ASCII 空白并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>尾部非空白结束的视图。</returns>
        [[nodiscard]] static StringView TrimEnd(StringView text) noexcept
        {
            const UInt8* table = WhitespaceTable();
            SizeType length = text.Length();
            while (length > 0 && table[static_cast<unsigned char>(text[length - 1])] != 0)
            {
                --length;
            }
            return StringView(text.Data(), length);
        }

        /// <summary>原地收缩可变缓冲区首尾空白，不移动任何字节。</summary>
        /// <param name="data">可写字符缓冲区。</param>
        /// <param name="length">有效字节数。</param>
        /// <returns>指向原缓冲区内部、收缩后的视图；调用方仍负责原缓冲区释放。</returns>
        [[nodiscard]] static StringView TrimInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return StringView(); }
            const UInt8* table = WhitespaceTable();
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

        /// <summary>判断文本是否全部由 ASCII 空白组成（空串视为空白）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全空白或无字符返回 true。</returns>
        [[nodiscard]] static bool IsBlank(StringView text) noexcept
        {
            return TrimStart(text).IsEmpty();
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_TRIMFAST_H
