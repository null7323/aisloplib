// ASL/Text/LineScanKernels.h
// 多行文本扫描内核
#ifndef ASL_TEXT_LINESCANKERNELS_H
#define ASL_TEXT_LINESCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>多行文本扫描内核工具。</summary>
    class LineScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineScanKernels() = delete;
        /// <summary>统计行数（空文本为 0；末尾换行不产生额外行）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n') { ++lines; }
            }
            if (text[text.Length() - 1] != '\n') { ++lines; }
            return lines;
        }
        /// <summary>返回首行内容（不含换行符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首行视图。</returns>
        [[nodiscard]] static StringView FirstLine(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n') { return text.SubView(0, i); }
            }
            return text;
        }
        /// <summary>返回末行内容（若以换行结尾则为空）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>末行视图。</returns>
        [[nodiscard]] static StringView LastLine(StringView text) noexcept
        {
            for (SizeType i = text.Length(); i > 0; --i)
            {
                if (text[i - 1] == '\n') { return text.SubView(i); }
            }
            return text;
        }
        /// <summary>收集每行起始偏移（不超过缓冲区容量）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offsets">输出数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>实际写入的起始偏移个数。</returns>
        static SizeType CollectStarts(StringView text, SizeType* offsets, SizeType capacity) noexcept
        {
            if (text.IsEmpty() || offsets == nullptr || capacity == 0) { return 0; }
            SizeType count = 0;
            offsets[count++] = 0;
            for (SizeType i = 0; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '\n')
                {
                    if (count >= capacity) { break; }
                    offsets[count++] = i + 1;
                }
            }
            return count;
        }
        /// <summary>计算偏移所在行的列号（0 起算，按字节）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">字节偏移。</param>
        /// <returns>列号；偏移越界返回 0。</returns>
        [[nodiscard]] static SizeType ColumnOf(StringView text, SizeType offset) noexcept
        {
            if (offset >= text.Length()) { return 0; }
            SizeType column = 0;
            SizeType i = offset;
            while (i > 0 && text[i - 1] != '\n') { --i; ++column; }
            return column;
        }

        public:
        /// <summary>逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-32 校验值。</returns>
        [[nodiscard]] static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                    }
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>逐位 CRC-16/IBM（反射多项式 0xA001）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-16 校验值。</returns>
        [[nodiscard]] static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt16 crc = 0xFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = static_cast<UInt16>((crc >> 1) ^ (0xA001u & (0u - (crc & 1u))));
                    }
                }
            }
            return crc;
        }

        /// <summary>Adler-32 滚动校验（模 65521）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Adler-32 校验值。</returns>
        [[nodiscard]] static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt32 a = 1, b = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    a = (a + data[i]) % 65521u;
                    b = (b + a) % 65521u;
                }
            }
            return (b << 16) | a;
        }

        /// <summary>Fletcher-16 校验（模 255）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Fletcher-16 校验值。</returns>
        [[nodiscard]] static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt16 sum1 = 0, sum2 = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    sum1 = static_cast<UInt16>((sum1 + data[i]) % 255u);
                    sum2 = static_cast<UInt16>((sum2 + sum1) % 255u);
                }
            }
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }

        /// <summary>8 位异或折叠校验（极简完整性检测）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>异或校验字节。</returns>
        [[nodiscard]] static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt8 result = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i) { result ^= data[i]; }
            }
            return result;
        }

    };
}
#endif  // ASL_TEXT_LINESCANKERNELS_H
