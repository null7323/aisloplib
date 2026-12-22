// ASL/Formats/PnmHeader.h
// PNM（PBM/PGM/PPM）头
#ifndef ASL_FORMATS_PNMHEADER_H
#define ASL_FORMATS_PNMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PNM 文件头摘要。</summary>
    struct PnmHeader
    {
        /// <summary>魔数（P1..P6）。</summary>
        String Magic;
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>最大采样值（P1/P4 恒为 1）。</summary>
        UInt32 MaxValue = 0;
        /// <summary>像素数据起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>是否为 ASCII 编码（P1/P2/P3）。</summary>
        bool IsAscii = false;
    };

    /// <summary>PNM 头解析器。</summary>
    /// <remarks>
    /// 头部是空白分隔的若干个十进制数，'#' 到行尾是注释，可以出现在任意两个
    /// 标记之间。P1/P4 只有宽高两个数（最大值为 1），其余格式还有最大采样值。
    /// 头部之后恰好一个空白字节，数据从这里开始。
    /// </remarks>
    class PnmHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PnmHeaderParser() = delete;
        /// <summary>解析 PNM 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PnmHeader& header)
        {
            if (data == nullptr || length < 2) { return false; }
            if (data[0] != 'P' || data[1] < '1' || data[1] > '6') { return false; }
            PnmHeader result;
            result.Magic.PushBack('P');
            result.Magic.PushBack(static_cast<char>(data[1]));
            result.IsAscii = data[1] <= '3';
            SizeType cursor = 2;
            UInt32 values[3] = {0, 0, 0};
            SizeType found = 0;
            const SizeType wanted = data[1] == '1' || data[1] == '4' ? 2 : 3;
            while (found < wanted && cursor < length)
            {
                if (SkipSeparators(data, length, cursor)) { continue; }
                if (!ReadNumber(data, length, cursor, values[found])) { return false; }
                ++found;
            }
            if (found < wanted) { return false; }
            result.Width = values[0];
            result.Height = values[1];
            result.MaxValue = wanted == 3 ? values[2] : 1;
            if (cursor < length && (data[cursor] == '\n' || data[cursor] == '\r'))
            {
                ++cursor;
            }
            result.DataOffset = cursor;
            header = std::move(result);
            return true;
        }
        /// <summary>计算像素数量。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>宽乘高。</returns>
        [[nodiscard]] static SizeType PixelCount(const PnmHeader& header) noexcept
        {
            return static_cast<SizeType>(header.Width) * static_cast<SizeType>(header.Height);
        }
    private:
        /// <summary>跳过分隔符与注释。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="cursor">游标。</param>
        /// <returns>是否发生了跳过。</returns>
        static bool SkipSeparators(const Byte* data, SizeType length, SizeType& cursor) noexcept
        {
            const SizeType start = cursor;
            while (cursor < length)
            {
                const Byte value = data[cursor];
                if (value == ' ' || value == '\t' || value == '\r' || value == '\n')
                {
                    ++cursor;
                    continue;
                }
                if (value == '#')
                {
                    while (cursor < length && data[cursor] != '\n') { ++cursor; }
                    continue;
                }
                break;
            }
            return cursor != start;
        }
        /// <summary>读取十进制数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="cursor">游标，成功后停在该数之后。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadNumber(const Byte* data, SizeType length, SizeType& cursor,
                               UInt32& value) noexcept
        {
            if (cursor >= length || data[cursor] < '0' || data[cursor] > '9') { return false; }
            UInt32 total = 0;
            while (cursor < length && data[cursor] >= '0' && data[cursor] <= '9')
            {
                total = total * 10 + static_cast<UInt32>(data[cursor] - '0');
                ++cursor;
            }
            value = total;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_PNMHEADER_H
