// ASL/Formats/OpenTypeTable.h
// sfnt / OpenType 表目录项
#ifndef ASL_FORMATS_OPENTYPETABL_H
#define ASL_FORMATS_OPENTYPETABL_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OpenType 表目录项。</summary>
    struct OpenTypeTableInfo
    {
        /// <summary>4 个 ASCII 字符的表标签（如 cmap、glyf、head）。</summary>
        String Tag;
        /// <summary>表校验和（大端）。</summary>
        UInt32 Checksum = 0;
        /// <summary>表在文件中的偏移（大端）。</summary>
        UInt32 Offset = 0;
        /// <summary>表长度（大端）。</summary>
        UInt32 Length = 0;
    };

    /// <summary>OpenType 表目录解析器。</summary>
    /// <remarks>
    /// sfnt 容器以 4 字节版本开头：0x00010000 为 TrueType 轮廓，
    /// OTTO 为 CFF 轮廓，true 为旧版 Apple 字体。偏移 4 处是表数量，
    /// 偏移 12 处开始是表目录，每项 16 字节：标签、校验和、偏移、长度。
    /// </remarks>
    class OpenTypeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpenTypeTable() = delete;
        /// <summary>解析表目录。</summary>
        /// <param name="data">字体文件字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="tables">输出表目录列表。</param>
        /// <returns>成功解析出的目录项个数；非 sfnt 文件返回 0。</returns>
        static SizeType Parse(const Byte* data, SizeType length,
                              Collections::List<OpenTypeTableInfo>& tables)
        {
            if (!IsSfnt(data, length) || length < 12) { return 0; }
            const SizeType declared = NumTables(data, length);
            const SizeType available = (length - 12) / 16;
            const SizeType limit = declared < available ? declared : available;
            Collections::List<OpenTypeTableInfo> result;
            for (SizeType index = 0; index < limit; ++index)
            {
                const Byte* entry = data + 12 + index * 16;
                OpenTypeTableInfo table;
                table.Tag = ReadTag(entry);
                table.Checksum = ReadBig32(entry + 4);
                table.Offset = ReadBig32(entry + 8);
                table.Length = ReadBig32(entry + 12);
                result.PushBack(std::move(table));
            }
            tables = std::move(result);
            return tables.Count();
        }
        /// <summary>读取声明的表数量。</summary>
        /// <param name="data">字体文件字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>表数量；缓冲不足时返回 0。</returns>
        [[nodiscard]] static UInt16 NumTables(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 6) { return 0; }
            return ReadBig16(data + 4);
        }
        /// <summary>判断是否为受支持的 sfnt 版本。</summary>
        /// <param name="data">字体文件字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>版本为 0x00010000、OTTO 或 true 时返回 true。</returns>
        [[nodiscard]] static bool IsSfnt(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            const UInt32 version = ReadBig32(data);
            return version == 0x00010000u || version == 0x4F54544Fu || version == 0x74727565u;
        }
    private:
        /// <summary>读取 4 字节表标签。</summary>
        /// <param name="entry">目录项首字节。</param>
        /// <returns>标签文本。</returns>
        static String ReadTag(const Byte* entry)
        {
            String tag;
            for (SizeType index = 0; index < 4; ++index)
            {
                tag.PushBack(static_cast<char>(entry[index]));
            }
            return tag;
        }
        /// <summary>按大端读取 16 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt16 ReadBig16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
        /// <summary>按大端读取 32 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            UInt32 value = 0;
            for (int index = 0; index < 4; ++index) { value = (value << 8) | data[index]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_OPENTYPETABL_H
