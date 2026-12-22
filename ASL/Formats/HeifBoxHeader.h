// ASL/Formats/HeifBoxHeader.h
// HEIF / ISOBMFF box 头部
#ifndef ASL_FORMATS_HEIFBOXHEADER_H
#define ASL_FORMATS_HEIFBOXHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ISOBMFF box 头部字段。</summary>
    struct HeifBoxHeaderInfo
    {
        /// <summary>box 类型的四个 ASCII 字符（如 ftyp、meta、mdat）。</summary>
        String Type;
        /// <summary>box 总字节数；0 表示延伸到文件末尾。</summary>
        UInt64 Length = 0;
        /// <summary>头部字节数（8 或 16）。</summary>
        SizeType HeaderSize = 8;
        /// <summary>是否使用 64 位扩展长度。</summary>
        bool UsesLargeLength = false;
    };

    /// <summary>ISOBMFF box 头部解析器。</summary>
    /// <remarks>
    /// 头部为 4 字节大端长度加 4 字节类型。长度为 1 时紧随其后 8 字节大端
    /// largesize（头部共 16 字节）；长度为 0 表示 box 一直延续到文件末尾；长度在
    /// 2~7 之间属于非法值。
    /// </remarks>
    class HeifBoxHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeifBoxHeader() = delete;

        /// <summary>解析 box 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>头部完整且长度合法返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, HeifBoxHeaderInfo& info)
        {
            info = HeifBoxHeaderInfo();
            if (data == nullptr || length < 8) { return false; }
            UInt64 boxLength = Read32Big(data);
            if (boxLength == 1)
            {
                if (length < 16) { return false; }
                boxLength = Read64Big(data + 8);
                info.UsesLargeLength = true;
                info.HeaderSize = 16;
            }
            else if (boxLength != 0 && boxLength < 8)
            {
                return false;
            }
            String type;
            for (SizeType index = 4; index < 8; ++index)
            {
                type.PushBack(static_cast<char>(data[index]));
            }
            info.Type = std::move(type);
            info.Length = boxLength;
            return true;
        }

        /// <summary>判断是否为容器型 box（内部还嵌套 box）。</summary>
        /// <param name="type">box 类型。</param>
        /// <returns>类型属于容器集合返回 true。</returns>
        [[nodiscard]] static bool IsContainerType(StringView type) noexcept
        {
            return type == StringView("meta") || type == StringView("moov")
                || type == StringView("trak") || type == StringView("iprp")
                || type == StringView("dinf");
        }

        /// <summary>计算负载起始偏移（头部之后）。</summary>
        /// <param name="info">头部字段。</param>
        /// <returns>负载在 box 内的偏移。</returns>
        [[nodiscard]] static SizeType PayloadOffset(const HeifBoxHeaderInfo& info) noexcept
        {
            return info.HeaderSize;
        }

    private:
        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read32Big(const Byte* data) noexcept
        {
            return (static_cast<UInt64>(data[0]) << 24) | (static_cast<UInt64>(data[1]) << 16)
                 | (static_cast<UInt64>(data[2]) << 8) | static_cast<UInt64>(data[3]);
        }

        /// <summary>读取大端 64 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64Big(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                value = (value << 8) | data[index];
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_HEIFBOXHEADER_H
