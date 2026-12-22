// ASL/Formats/MarcRecord.h
// MARC21 书目记录头与 001 控制号
#ifndef ASL_FORMATS_MARCRECORD_H
#define ASL_FORMATS_MARCRECORD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MARC21 记录字段摘要。</summary>
    struct MarcRecordFields
    {
        /// <summary>记录总长度（记录头 0-4 字节的 5 位数字）。</summary>
        SizeType RecordLength = 0;
        /// <summary>记录状态（记录头第 5 字节，如 n 新记录、c 更正）。</summary>
        char Status = ' ';
        /// <summary>数据基地址（记录头 12-16 字节，目录之后的字段数据起点）。</summary>
        SizeType BaseAddress = 0;
        /// <summary>目录项个数。</summary>
        SizeType FieldCount = 0;
        /// <summary>001 控制号（字段数据去掉结尾 0x1E）。</summary>
        String ControlNumber;
    };

    /// <summary>MARC21 记录解析器。</summary>
    /// <remarks>
    /// 记录头固定 24 字节：0-4 记录长度、5 记录状态、6 记录类型、7 书目级别、
    /// 12-16 数据基地址，20-23 为 "4500" 目录项映射。目录从偏移 24 开始，
    /// 每项 12 字节：3 字节标签、4 字节字段长度、5 字节起始位置，直到 0x1E
    /// 结束。字段数据位于基地址加起始位置处，以 0x1E 结束，整条记录以 0x1D 结束。
    /// </remarks>
    class MarcRecord final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarcRecord() = delete;
        /// <summary>记录头字节数。</summary>
        static constexpr SizeType LeaderSize = 24;
        /// <summary>判断记录头是否合法。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>长度足够且关键字段为数字返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < LeaderSize) { return false; }
            for (SizeType index = 0; index < 5; ++index)
            {
                if (!IsDigit(data[index])) { return false; }
            }
            for (SizeType index = 12; index < 17; ++index)
            {
                if (!IsDigit(data[index])) { return false; }
            }
            return true;
        }
        /// <summary>解析记录头与 001 控制号。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, MarcRecordFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            MarcRecordFields result;
            result.RecordLength = static_cast<SizeType>(Digits(data, 0, 5));
            result.Status = static_cast<char>(data[5]);
            result.BaseAddress = static_cast<SizeType>(Digits(data, 12, 5));
            SizeType position = LeaderSize;
            while (position + 12 <= length && data[position] != 0x1E)
            {
                ++result.FieldCount;
                if (data[position] == '0' && data[position + 1] == '0' && data[position + 2] == '1')
                {
                    const SizeType fieldLength = static_cast<SizeType>(Digits(data, position + 3, 4));
                    const SizeType start = static_cast<SizeType>(Digits(data, position + 7, 5));
                    const SizeType begin = result.BaseAddress + start;
                    for (SizeType index = 0; index < fieldLength && begin + index < length; ++index)
                    {
                        const Byte value = data[begin + index];
                        if (value == 0x1E) { break; }
                        result.ControlNumber.PushBack(static_cast<char>(value));
                    }
                }
                position += 12;
            }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断标签是否为控制字段（00X）。</summary>
        /// <param name="tag">三字符标签。</param>
        /// <returns>以两个 0 开头返回 true。</returns>
        [[nodiscard]] static bool IsControlField(StringView tag) noexcept
        {
            return tag.Length() == 3 && tag.Data()[0] == '0' && tag.Data()[1] == '0';
        }
    private:
        /// <summary>判断字节是否为 ASCII 数字。</summary>
        /// <param name="value">字节。</param>
        /// <returns>是数字返回 true。</returns>
        static bool IsDigit(Byte value) noexcept
        {
            return value >= '0' && value <= '9';
        }
        /// <summary>读取定长十进制数字段。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="offset">起点。</param>
        /// <param name="count">位数。</param>
        /// <returns>数值；遇到非数字停止。</returns>
        static UInt32 Digits(const Byte* data, SizeType offset, SizeType count) noexcept
        {
            UInt32 value = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Byte digit = data[offset + index];
                if (!IsDigit(digit)) { break; }
                value = value * 10 + static_cast<UInt32>(digit - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_MARCRECORD_H
