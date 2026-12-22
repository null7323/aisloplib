// ASL/Formats/PdfXref.h
// PDF 交叉引用表
#ifndef ASL_FORMATS_PDFXREF_H
#define ASL_FORMATS_PDFXREF_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>PDF 交叉引用表摘要。</summary>
    struct PdfXrefInfo
    {
        /// <summary>是否找到 xref 关键字。</summary>
        bool FoundXref = false;
        /// <summary>首个对象号。</summary>
        UInt32 FirstObject = 0;
        /// <summary>条目数量。</summary>
        UInt32 EntryCount = 0;
        /// <summary>是否为增量更新的 trailer（/Prev）。</summary>
        bool HasPrev = false;
        /// <summary>trailer 中的 /Size。</summary>
        UInt64 DeclaredSize = 0;
        /// <summary>trailer 中的 /Root 引用对象号。</summary>
        UInt32 RootObject = 0;
        /// <summary>xref 起始偏移。</summary>
        SizeType XrefOffset = 0;
    };

    /// <summary>PDF 交叉引用表解析器（只解析经典 xref，不处理流对象）。</summary>
    class PdfXref final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PdfXref() = delete;
        /// <summary>从文件末尾向前查找 "startxref" 并读取偏移。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">输出 xref 偏移。</param>
        /// <returns>找到返回 true。</returns>
        static bool FindStartXref(const Byte* data, SizeType count, SizeType& offset) noexcept
        {
            offset = 0;
            if (data == nullptr || count < 9) { return false; }
            static const char kKeyword[9] = {'s', 't', 'a', 'r', 't', 'x', 'r', 'e', 'f'};
            SizeType position = count;
            while (position > 9)
            {
                --position;
                bool matched = true;
                for (SizeType i = 0; i < 9; ++i)
                {
                    if (data[position + i] != static_cast<Byte>(kKeyword[i]))
                    {
                        matched = false;
                        break;
                    }
                }
                if (!matched) { continue; }
                SizeType cursor = position + 9;
                while (cursor < count && (data[cursor] == ' ' || data[cursor] == '\r'
                                          || data[cursor] == '\n'))
                {
                    ++cursor;
                }
                SizeType value = 0;
                while (cursor < count && data[cursor] >= '0' && data[cursor] <= '9')
                {
                    value = value * 10 + static_cast<SizeType>(data[cursor] - '0');
                    ++cursor;
                }
                offset = value;
                return true;
            }
            return false;
        }
        /// <summary>在给定偏移处解析 xref 表头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">xref 偏移。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SizeType offset, PdfXrefInfo& info) noexcept
        {
            info = PdfXrefInfo();
            if (data == nullptr || offset + 4 > count) { return false; }
            static const char kKeyword[4] = {'x', 'r', 'e', 'f'};
            for (SizeType i = 0; i < 4; ++i)
            {
                if (data[offset + i] != static_cast<Byte>(kKeyword[i])) { return false; }
            }
            info.FoundXref = true;
            info.XrefOffset = offset;
            SizeType cursor = offset + 4;
            cursor = SkipSpace(data, count, cursor);
            info.FirstObject = ReadUnsigned(data, count, cursor);
            cursor = SkipSpace(data, count, cursor);
            info.EntryCount = ReadUnsigned(data, count, cursor);
            // 向后寻找 trailer 关键字（跳过不定长的 xref 条目区）。
            SizeType scan = cursor;
            while (scan + 7 < count)
            {
                if (data[scan] == 't' && data[scan + 1] == 'r' && data[scan + 2] == 'a'
                    && data[scan + 3] == 'i' && data[scan + 4] == 'l' && data[scan + 5] == 'e'
                    && data[scan + 6] == 'r')
                {
                    break;
                }
                ++scan;
            }
            if (scan + 7 < count)
            {
                for (SizeType i = scan; i + 1 < count; ++i)
                {
                    if (data[i] == '/' && data[i + 1] == 'P' && i + 4 < count
                        && data[i + 2] == 'r' && data[i + 3] == 'e' && data[i + 4] == 'v')
                    {
                        info.HasPrev = true;
                    }
                    if (data[i] == '>' && data[i + 1] == '>') { break; }
                }
            }
            return true;
        }
    private:
        /// <summary>跳过空白。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="cursor">游标。</param>
        /// <returns>新的游标。</returns>
        [[nodiscard]] static SizeType SkipSpace(const Byte* data, SizeType count,
                                                SizeType cursor) noexcept
        {
            while (cursor < count && (data[cursor] == ' ' || data[cursor] == '\r'
                                      || data[cursor] == '\n' || data[cursor] == '\t'))
            {
                ++cursor;
            }
            return cursor;
        }
        /// <summary>读取无符号整数。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="cursor">游标（就地推进）。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUnsigned(const Byte* data, SizeType count, SizeType& cursor) noexcept
        {
            UInt32 value = 0;
            while (cursor < count && data[cursor] >= '0' && data[cursor] <= '9')
            {
                value = value * 10 + static_cast<UInt32>(data[cursor] - '0');
                ++cursor;
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_PDFXREF_H
