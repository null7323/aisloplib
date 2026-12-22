// ASL/Formats/IsoBmffBox.h
// ISO 基础媒体文件格式的盒结构
#ifndef ASL_FORMATS_ISOBMFFBOX_H
#define ASL_FORMATS_ISOBMFFBOX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一个 ISOBMFF 盒的头。</summary>
    struct IsoBmffBox
    {
        /// <summary>盒类型（四字符，如 ftyp、moov、mdat）。</summary>
        String Type;
        /// <summary>32 位长度字段的原始值。</summary>
        UInt64 Size = 0;
        /// <summary>是否使用 64 位 largesize。</summary>
        bool LargeSize = false;
        /// <summary>长度字段为 0（表示延伸到文件末尾）。</summary>
        bool ExtendsToEnd = false;
        /// <summary>盒体起始偏移（相对本盒起点之后的偏移量）。</summary>
        SizeType HeaderSize = 0;
    };

    /// <summary>ISOBMFF 盒头解析器。</summary>
    /// <remarks>
    /// 长度字段有三种含义：0 表示延伸到文件末尾，1 表示后面还有 8 字节的
    /// largesize，其余值就是盒总长。盒类型总是紧随长度字段的四个字节，
    /// 因此先读长度再读类型，偏移按是否为 largesize 决定。
    /// </remarks>
    class IsoBmffBoxParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IsoBmffBoxParser() = delete;
        /// <summary>在给定偏移处解析一个盒头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">盒起点偏移。</param>
        /// <param name="box">输出盒头。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, SizeType offset, IsoBmffBox& box)
        {
            if (data == nullptr || offset + 8 > length) { return false; }
            IsoBmffBox result;
            const UInt32 size32 = ReadUInt32(data + offset);
            String type;
            for (SizeType index = 0; index < 4; ++index)
            {
                const Byte value = data[offset + 4 + index];
                if (value < 0x20 || value > 0x7E) { return false; }
                type.PushBack(static_cast<char>(value));
            }
            result.Type = type;
            if (size32 == 0)
            {
                result.ExtendsToEnd = true;
                result.Size = length - offset;
                result.HeaderSize = 8;
            }
            else if (size32 == 1)
            {
                if (offset + 16 > length) { return false; }
                result.LargeSize = true;
                result.Size = ReadUInt64(data + offset + 8);
                result.HeaderSize = 16;
            }
            else
            {
                result.Size = size32;
                result.HeaderSize = 8;
            }
            box = std::move(result);
            return true;
        }
        /// <summary>求下一个同级盒的偏移。</summary>
        /// <param name="box">当前盒头。</param>
        /// <param name="offset">当前盒起点偏移。</param>
        /// <returns>下一个盒的偏移。</returns>
        [[nodiscard]] static SizeType NextOffset(const IsoBmffBox& box, SizeType offset) noexcept
        {
            return offset + static_cast<SizeType>(box.Size);
        }
    private:
        /// <summary>读取大端 32 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
        /// <summary>读取大端 64 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt64 ReadUInt64(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                value = (value << 8) | static_cast<UInt64>(data[index]);
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ISOBMFFBOX_H
