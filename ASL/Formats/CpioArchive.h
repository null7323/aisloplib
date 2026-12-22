// ASL/Formats/CpioArchive.h
// cpio newc 条目头
#ifndef ASL_FORMATS_CPIOARCHIVE_H
#define ASL_FORMATS_CPIOARCHIVE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>cpio 条目头摘要。</summary>
    struct CpioEntryHeader
    {
        /// <summary>魔数文本（070701 为 newc，070702 为带校验和）。</summary>
        String Magic;
        /// <summary>权限与文件类型（st_mode）。</summary>
        UInt32 Mode = 0;
        /// <summary>文件大小。</summary>
        UInt32 FileSize = 0;
        /// <summary>修改时间（Unix 秒）。</summary>
        UInt32 ModifiedTime = 0;
        /// <summary>条目名（含结尾 NUL 之前的文本）。</summary>
        String Name;
    };

    /// <summary>cpio 归档解析器。</summary>
    /// <remarks>
    /// newc 格式的 13 个字段全部是 8 位十六进制 ASCII，紧随 110 字节头的是
    /// 名字（namesize 含结尾 NUL），再补齐到 4 字节边界后才是正文。
    /// 这里给出"解析头并算出下一条目偏移"的入口，调用方据此顺序遍历。
    /// </remarks>
    class CpioHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CpioHeaderParser() = delete;
        /// <summary>解析一个条目头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="entry">输出条目。</param>
        /// <param name="nextOffset">输出下一条目的起始偏移。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, CpioEntryHeader& entry,
                          SizeType& nextOffset)
        {
            nextOffset = 0;
            if (data == nullptr || length < 110) { return false; }
            if (data[0] != '0' || data[1] != '7' || data[2] != '0' || data[3] != '7')
            {
                return false;
            }
            CpioEntryHeader result;
            for (SizeType index = 0; index < 6; ++index)
            {
                result.Magic.PushBack(static_cast<char>(data[index]));
            }
            result.Mode = ReadHex(data + 14, 8);
            result.ModifiedTime = ReadHex(data + 46, 8);
            result.FileSize = ReadHex(data + 54, 8);
            const UInt32 nameSize = ReadHex(data + 94, 8);
            if (nameSize == 0 || 110 + nameSize > length) { return false; }
            for (UInt32 index = 0; index < nameSize; ++index)
            {
                const Byte value = data[110 + index];
                if (value == 0) { break; }
                result.Name.PushBack(static_cast<char>(value));
            }
            SizeType offset = Align4(110 + nameSize);
            offset = Align4(offset + result.FileSize);
            if (offset > length) { return false; }
            nextOffset = offset;
            entry = std::move(result);
            return true;
        }
        /// <summary>判断是否为归档结束标记。</summary>
        /// <param name="entry">条目。</param>
        /// <returns>名字为 TRAILER!!! 返回 true。</returns>
        [[nodiscard]] static bool IsTrailer(const CpioEntryHeader& entry)
        {
            return entry.Name == String(StringView("TRAILER!!!"));
        }
    private:
        /// <summary>向上对齐到 4 字节。</summary>
        /// <param name="value">长度。</param>
        /// <returns>对齐后的长度。</returns>
        static SizeType Align4(SizeType value) noexcept
        {
            return (value + 3u) & ~static_cast<SizeType>(3);
        }
        /// <summary>读取十六进制字段。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="capacity">字段长度。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadHex(const Byte* data, SizeType capacity) noexcept
        {
            UInt32 value = 0;
            for (SizeType index = 0; index < capacity; ++index)
            {
                const Byte digit = data[index];
                UInt32 part = 0;
                if (digit >= '0' && digit <= '9') { part = static_cast<UInt32>(digit - '0'); }
                else if (digit >= 'a' && digit <= 'f')
                {
                    part = static_cast<UInt32>(digit - 'a' + 10);
                }
                else if (digit >= 'A' && digit <= 'F')
                {
                    part = static_cast<UInt32>(digit - 'A' + 10);
                }
                else
                {
                    break;
                }
                value = (value << 4) | part;
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_CPIOARCHIVE_H
