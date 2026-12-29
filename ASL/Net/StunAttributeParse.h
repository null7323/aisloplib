// ASL/Net/StunAttributeParse.h
// STUN 属性 TLV 解析工具
#ifndef ASL_NET_STUNATTRIBUTEPARSE_H
#define ASL_NET_STUNATTRIBUTEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>STUN 属性 TLV 解析工具。</summary>
    class StunAttributeParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        StunAttributeParse() = delete;

        /// <summary>从指定偏移读取下一条 STUN 属性头。</summary>
        /// <param name="data">STUN 属性区字节。</param>
        /// <param name="offset">当前偏移。</param>
        /// <param name="type">输出属性类型。</param>
        /// <param name="length">输出属性长度。</param>
        /// <param name="valueOffset">输出属性值起始偏移。</param>
        /// <returns>存在完整属性返回 true。</returns>
        [[nodiscard]] static bool Next(StringView data, SizeType offset, UInt16& type, UInt16& length, SizeType& valueOffset) noexcept
        {
            if (offset + 4 > data.Length()) { return false; }
            type = static_cast<UInt16>((static_cast<UInt8>(data[offset]) << 8) | static_cast<UInt8>(data[offset + 1]));
            length = static_cast<UInt16>((static_cast<UInt8>(data[offset + 2]) << 8) | static_cast<UInt8>(data[offset + 3]));
            valueOffset = offset + 4;
            const SizeType padded = (static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3);
            return padded <= data.Length() - valueOffset;
        }

        /// <summary>按属性头给出的长度取属性值视图（不含填充）。</summary>
        /// <param name="data">STUN 属性区字节。</param>
        /// <param name="valueOffset">属性值起始偏移。</param>
        /// <param name="length">属性值长度。</param>
        /// <returns>属性值视图；越界返回空视图。</returns>
        [[nodiscard]] static StringView Value(StringView data, SizeType valueOffset, UInt16 length) noexcept
        {
            if (valueOffset + static_cast<SizeType>(length) > data.Length()) { return StringView(); }
            return data.SubView(valueOffset, length);
        }

        /// <summary>统计属性区内的完整属性数量。</summary>
        /// <param name="data">STUN 属性区字节。</param>
        /// <returns>属性数量。</returns>
        [[nodiscard]] static SizeType Count(StringView data) noexcept
        {
                        SizeType offset = 0, count = 0, valueOffset = 0;
                        UInt16 type = 0, length = 0;
            while (Next(data, offset, type, length, valueOffset))
            {
                offset = valueOffset + ((static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3));
                ++count;
            }
            return count;
        }

        /// <summary>判断属性类型是否为 XOR-MAPPED-ADDRESS 或 MAPPED-ADDRESS。</summary>
        /// <param name="type">属性类型。</param>
        /// <returns>地址类属性返回 true。</returns>
        [[nodiscard]] static bool IsMappedAddress(UInt16 type) noexcept
        {
            return type == 0x0001u || type == 0x0020u;
        }

        /// <summary>计算 STUN 属性 4 字节对齐后的填充长度。</summary>
        /// <param name="length">原始属性值长度。</param>
        /// <returns>对齐后长度。</returns>
        [[nodiscard]] static UInt16 PaddedLength(UInt16 length) noexcept
        {
            return static_cast<UInt16>((static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3));
        }

    };
}
#endif  // ASL_NET_STUNATTRIBUTEPARSE_H
