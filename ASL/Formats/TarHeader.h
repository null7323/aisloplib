// ASL/Formats/TarHeader.h
// tar 512 字节文件头
#ifndef ASL_FORMATS_TARHEADER_H
#define ASL_FORMATS_TARHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>tar 成员头摘要。</summary>
    struct TarHeader
    {
        /// <summary>文件名（不含 prefix）。</summary>
        String Name;
        /// <summary>Ustar 的前缀目录。</summary>
        String Prefix;
        /// <summary>链接目标（符号链接/硬链接）。</summary>
        String LinkName;
        /// <summary>文件大小（字节）。</summary>
        UInt64 Size = 0;
        /// <summary>修改时间（Unix 秒）。</summary>
        Int64 ModifiedTime = 0;
        /// <summary>类型标志（'0' 普通文件、'5' 目录、'2' 符号链接）。</summary>
        char TypeFlag = '0';
        /// <summary>是否带 ustar 魔数。</summary>
        bool IsUstar = false;
    };

    /// <summary>tar 头解析器。</summary>
    /// <remarks>
    /// 数值字段是八进制 ASCII，可能用 NUL 或空格补齐；大小字段还允许
    /// 首字节置位的 GNU base-256 形式（用于超过 8GB 的文件），这里一并支持。
    /// 头长度固定 512 字节，正文按大小向上取整到 512 的倍数。
    /// </remarks>
    class TarHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TarHeaderParser() = delete;
        /// <summary>解析 512 字节头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, TarHeader& header)
        {
            if (data == nullptr || length < 512) { return false; }
            if (data[0] == 0) { return false; }
            TarHeader result;
            result.Name = ReadString(data, 100);
            result.Size = ReadOctal(data + 124, 12);
            if ((data[124] & 0x80u) != 0)
            {
                UInt64 value = 0;
                for (SizeType index = 1; index < 12; ++index)
                {
                    value = (value << 8) | data[124 + index];
                }
                result.Size = value;
            }
            result.ModifiedTime = static_cast<Int64>(ReadOctal(data + 136, 12));
            result.TypeFlag = static_cast<char>(data[156]);
            if (result.TypeFlag == 0) { result.TypeFlag = '0'; }
            result.LinkName = ReadString(data + 157, 100);
            result.IsUstar = data[257] == 'u' && data[258] == 's' && data[259] == 't' &&
                             data[260] == 'a' && data[261] == 'r';
            result.Prefix = ReadString(data + 345, 155);
            header = std::move(result);
            return true;
        }
        /// <summary>求正文占用的字节数（按 512 对齐）。</summary>
        /// <param name="size">文件大小。</param>
        /// <returns>对齐后的字节数。</returns>
        [[nodiscard]] static UInt64 PaddedSize(UInt64 size) noexcept
        {
            return ((size + 511u) / 512u) * 512u;
        }
    private:
        /// <summary>读取定长字符串字段。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="capacity">字段长度。</param>
        /// <returns>字符串（去掉尾部 NUL）。</returns>
        static String ReadString(const Byte* data, SizeType capacity)
        {
            String result;
            for (SizeType index = 0; index < capacity; ++index)
            {
                if (data[index] == 0) { break; }
                result.PushBack(static_cast<char>(data[index]));
            }
            return result;
        }
        /// <summary>读取八进制字段。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="capacity">字段长度。</param>
        /// <returns>数值（遇到非八进制字符即停止）。</returns>
        static UInt64 ReadOctal(const Byte* data, SizeType capacity) noexcept
        {
            UInt64 value = 0;
            SizeType index = 0;
            while (index < capacity && (data[index] == ' ' || data[index] == 0)) { ++index; }
            for (; index < capacity; ++index)
            {
                const Byte digit = data[index];
                if (digit < '0' || digit > '7') { break; }
                value = value * 8 + static_cast<UInt64>(digit - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_TARHEADER_H
