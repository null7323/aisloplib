// ASL/Formats/Jbig2Header.h
// JBIG2 文件头
#ifndef ASL_FORMATS_JBIG2HEADER_H
#define ASL_FORMATS_JBIG2HEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JBIG2 文件头字段。</summary>
    struct Jbig2HeaderFields
    {
        /// <summary>标志字节（偏移 8）。</summary>
        UInt8 Flags = 0;
        /// <summary>是否顺序组织（true）还是随机访问组织。</summary>
        bool Sequential = true;
        /// <summary>是否包含页数（标志位第 1 位为 0 表示已知）。</summary>
        bool PageCountKnown = true;
        /// <summary>页数（32 位大端，仅 PageCountKnown 为真时有效）。</summary>
        UInt32 PageCount = 0;
    };

    /// <summary>JBIG2 文件头解析器。</summary>
    /// <remarks>
    /// 文件头是 8 字节魔数 0x97 0x4A 0x42 0x32 0x0D 0x0A 0x1A 0x0A，
    /// 紧跟 1 字节标志：第 0 位为 0 表示顺序组织、为 1 表示随机访问；
    /// 第 1 位为 0 表示随后的 4 字节大端字段给出页数、为 1 表示页数未知。
    /// 该 4 字节页数字段仅在页数已知时出现。
    /// </remarks>
    class Jbig2Header final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Jbig2Header() = delete;
        /// <summary>魔数长度。</summary>
        static constexpr SizeType MagicSize = 8;
        /// <summary>判断是否为 JBIG2 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < MagicSize) { return false; }
            const Byte magic[MagicSize] = {0x97, 0x4A, 0x42, 0x32, 0x0D, 0x0A, 0x1A, 0x0A};
            for (SizeType index = 0; index < MagicSize; ++index)
            {
                if (data[index] != magic[index]) { return false; }
            }
            return true;
        }
        /// <summary>解析 JBIG2 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数匹配且标志字节存在返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Jbig2HeaderFields& fields)
        {
            if (!IsValid(data, length) || length < 9) { return false; }
            Jbig2HeaderFields result;
            result.Flags = data[8];
            result.Sequential = (result.Flags & 0x01) == 0;
            result.PageCountKnown = (result.Flags & 0x02) == 0;
            if (result.PageCountKnown && length >= 13)
            {
                result.PageCount = (static_cast<UInt32>(data[9]) << 24) |
                                   (static_cast<UInt32>(data[10]) << 16) |
                                   (static_cast<UInt32>(data[11]) << 8) |
                                   static_cast<UInt32>(data[12]);
            }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断是否为随机访问组织。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>非顺序组织返回 true。</returns>
        [[nodiscard]] static bool IsRandomAccess(const Jbig2HeaderFields& fields) noexcept
        {
            return !fields.Sequential;
        }
    };
}
#endif  // ASL_FORMATS_JBIG2HEADER_H
