// ASL/Formats/MatroskaEbml.h
// Matroska / WebM 的 EBML 头
#ifndef ASL_FORMATS_MATROSKAEBML_H
#define ASL_FORMATS_MATROSKAEBML_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>EBML 头字段。</summary>
    struct MatroskaEbmlInfo
    {
        /// <summary>文档类型（matroska 或 webm）。</summary>
        String DocType;
        /// <summary>文档类型版本。</summary>
        UInt32 DocTypeVersion = 0;
        /// <summary>EBML 头负载字节数。</summary>
        SizeType EbmlHeaderLength = 0;
        /// <summary>是否为 WebM 文档。</summary>
        bool IsWebm = false;
    };

    /// <summary>EBML 头解析器。</summary>
    /// <remarks>
    /// 起始 4 字节为 0x1A45DFA3，随后是可变长整数（VINT）表示的头部长度，再往后是
    /// 若干个 ID + 长度 + 负载的元素。本类只识别 DocType(0x4282) 与
    /// DocTypeVersion(0x4287)，长度未知（全 1）的元素按越界处理。
    /// </remarks>
    class MatroskaEbml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatroskaEbml() = delete;

        /// <summary>解析 EBML 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>标识匹配且 DocType 非空返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, MatroskaEbmlInfo& info)
        {
            info = MatroskaEbmlInfo();
            if (!HasSignature(data, length) || length < 6) { return false; }
            SizeType cursor = 4;
            UInt64 headerLength = 0;
            if (!ReadVint(data, length, cursor, false, headerLength)) { return false; }
            const SizeType end = cursor + static_cast<SizeType>(headerLength);
            if (end > length) { return false; }
            info.EbmlHeaderLength = static_cast<SizeType>(headerLength);
            while (cursor < end)
            {
                UInt64 id = 0;
                UInt64 size = 0;
                if (!ReadVint(data, length, cursor, true, id)) { return false; }
                if (!ReadVint(data, length, cursor, false, size)) { return false; }
                const SizeType body = cursor + static_cast<SizeType>(size);
                if (body > length) { return false; }
                if (id == 0x4282) { info.DocType = ReadText(data + cursor, size); }
                else if (id == 0x4287) { info.DocTypeVersion = ReadNumber(data + cursor, size); }
                cursor = body;
            }
            info.IsWebm = info.DocType == String("webm");
            return !info.DocType.IsEmpty();
        }

        /// <summary>判断缓冲是否以 EBML 标识开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>4 字节标识匹配返回 true。</returns>
        [[nodiscard]] static bool HasSignature(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == 0x1A && data[1] == 0x45 && data[2] == 0xDF && data[3] == 0xA3;
        }

    private:
        /// <summary>读取一个 VINT，推进偏移。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">当前偏移，读取后前进。</param>
        /// <param name="keepMarker">是否保留长度标记位（ID 用真）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>读取成功返回 true。</returns>
        [[nodiscard]] static bool ReadVint(const Byte* data, SizeType length, SizeType& offset,
                                           bool keepMarker, UInt64& value) noexcept
        {
            if (offset >= length || data[offset] == 0) { return false; }
            const Byte first = data[offset];
            Byte mask = 0x80;
            SizeType width = 1;
            while ((first & mask) == 0)
            {
                mask = static_cast<Byte>(mask >> 1);
                ++width;
            }
            if (offset + width > length) { return false; }
            UInt64 result = keepMarker ? static_cast<UInt64>(first)
                                       : static_cast<UInt64>(first & static_cast<Byte>(~mask));
            for (SizeType index = 1; index < width; ++index)
            {
                result = (result << 8) | data[offset + index];
            }
            offset += width;
            value = result;
            return true;
        }

        /// <summary>读取定长文本。</summary>
        /// <param name="data">负载指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static String ReadText(const Byte* data, UInt64 length)
        {
            String result;
            for (UInt64 index = 0; index < length; ++index)
            {
                result.PushBack(static_cast<char>(data[index]));
            }
            return result;
        }

        /// <summary>读取大端无符号整数（最多 4 字节）。</summary>
        /// <param name="data">负载指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadNumber(const Byte* data, UInt64 length) noexcept
        {
            UInt32 value = 0;
            for (UInt64 index = 0; index < length && index < 4; ++index)
            {
                value = (value << 8) | data[index];
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_MATROSKAEBML_H
