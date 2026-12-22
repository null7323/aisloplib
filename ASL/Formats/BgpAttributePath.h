// ASL/Formats/BgpAttributePath.h
// BGP UPDATE 路径属性列表解析
#ifndef ASL_FORMATS_BGPATTRIBUTEPATH_H
#define ASL_FORMATS_BGPATTRIBUTEPATH_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>单条 BGP 路径属性。</summary>
    struct BgpAttributePathInfo
    {
        /// <summary>属性标志（0x80 可选、0x40 传递、0x10 扩展长度）。</summary>
        UInt8 Flags = 0;
        /// <summary>属性类型（1 ORIGIN、2 AS_PATH、4 MED、8 COMMUNITY）。</summary>
        UInt8 Type = 0;
        /// <summary>属性值字节数。</summary>
        UInt16 Length = 0;
        /// <summary>AS_PATH 的属性值长度依赖 2 字节还是 4 字节 AS 号，此处标记未解码。</summary>
        bool Skipped = false;
        /// <summary>属性值原始字节；AS_PATH 时为空。</summary>
        String Value;
    };

    /// <summary>BGP 路径属性列表解析器。</summary>
    /// <remarks>
    /// 属性格式为 1 字节标志、1 字节类型、1 或 2 字节长度、若干字节值：
    /// 标志位 0x10 置位时长度为 16 位，否则为 8 位。AS_PATH 的取值语义
    /// 取决于会话是否协商 4 字节 AS 号，因此只跳过其字节而不解码。
    /// </remarks>
    class BgpAttributePath final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BgpAttributePath() = delete;
        /// <summary>解析路径属性序列。</summary>
        /// <param name="data">属性段字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="attributes">输出属性列表。</param>
        /// <returns>成功解析出的属性条数。</returns>
        static SizeType Parse(const Byte* data, SizeType length,
                              Collections::List<BgpAttributePathInfo>& attributes)
        {
            Collections::List<BgpAttributePathInfo> result;
            if (data == nullptr) { return 0; }
            SizeType offset = 0;
            while (offset + 3 <= length)
            {
                const UInt8 flags = data[offset];
                const UInt8 type = data[offset + 1];
                const bool extended = (flags & 0x10) != 0;
                const SizeType headerSize = extended ? 4 : 3;
                if (offset + headerSize > length) { break; }
                const SizeType valueLength = extended
                    ? (static_cast<SizeType>(data[offset + 2]) << 8 | data[offset + 3])
                    : data[offset + 2];
                if (offset + headerSize + valueLength > length) { break; }
                BgpAttributePathInfo attribute;
                attribute.Flags = flags;
                attribute.Type = type;
                attribute.Length = static_cast<UInt16>(valueLength);
                attribute.Skipped = type == 2;
                if (!attribute.Skipped)
                {
                    for (SizeType index = 0; index < valueLength; ++index)
                    {
                        attribute.Value.PushBack(static_cast<char>(data[offset + headerSize + index]));
                    }
                }
                result.PushBack(std::move(attribute));
                offset += headerSize + valueLength;
            }
            attributes = std::move(result);
            return attributes.Count();
        }
        /// <summary>统计属性段中 AS_PATH 属性的条数。</summary>
        /// <param name="attributes">属性列表。</param>
        /// <returns>类型为 2 的属性个数。</returns>
        [[nodiscard]] static SizeType CountAsPath(
            const Collections::List<BgpAttributePathInfo>& attributes) noexcept
        {
            SizeType count = 0;
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                if (attributes[index].Type == 2) { ++count; }
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_BGPATTRIBUTEPATH_H
