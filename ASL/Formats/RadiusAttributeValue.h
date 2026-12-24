// ASL/Formats/RadiusAttributeValue.h
// RADIUS 属性（type-length-value）逐条遍历
#ifndef ASL_FORMATS_RADIUSATTRIBUTEVALUE_H
#define ASL_FORMATS_RADIUSATTRIBUTEVALUE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>单条 RADIUS 属性。</summary>
    struct RadiusAttributeValueInfo
    {
        /// <summary>属性类型（1 字节）。</summary>
        UInt8 Type = 0;
        /// <summary>属性总长度，含类型与长度两个字节。</summary>
        UInt8 Length = 0;
        /// <summary>属性值字节对应的文本。</summary>
        String Value;
        /// <summary>供应商编号，仅供应商私有属性有效。</summary>
        UInt32 VendorId = 0;
        /// <summary>是否为供应商私有属性（Type 26）。</summary>
        bool IsVendor = false;
        /// <summary>供应商子属性条数。</summary>
        SizeType SubAttributeCount = 0;
    };

    /// <summary>RADIUS 属性解析器。</summary>
    class RadiusAttributeValue final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RadiusAttributeValue() = delete;
        /// <summary>逐条解析属性序列。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="attributes">输出属性列表。</param>
        /// <returns>解析出的属性条数。</returns>
        static SizeType Parse(const Byte* data, SizeType length,
                              Collections::List<RadiusAttributeValueInfo>& attributes)
        {
            attributes.Clear();
            attributes.Reserve(length);
            if (data == nullptr) { return 0; }
            SizeType offset = 0;
            while (offset + 2 <= length)
            {
                const UInt8 type = data[offset];
                const SizeType total = static_cast<SizeType>(data[offset + 1]);
                if (total < 2 || offset + total > length) { break; }
                RadiusAttributeValueInfo info;
                info.Type = type;
                info.Length = static_cast<UInt8>(total);
                info.Value = ToText(data + offset + 2, total - 2);
                info.IsVendor = type == 26;
                if (info.IsVendor && total >= 6)
                {
                    info.VendorId = (static_cast<UInt32>(data[offset + 2]) << 24)
                                  | (static_cast<UInt32>(data[offset + 3]) << 16)
                                  | (static_cast<UInt32>(data[offset + 4]) << 8)
                                  | static_cast<UInt32>(data[offset + 5]);
                    info.SubAttributeCount = CountSubAttributes(data + offset + 6, total - 6);
                }
                attributes.PushBack(std::move(info));
                offset += total;
            }
            return attributes.Count();
        }
        /// <summary>统计供应商子属性条数。</summary>
        /// <param name="data">子属性字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>子属性条数。</returns>
        static SizeType CountSubAttributes(const Byte* data, SizeType length)
        {
            SizeType count = 0;
            SizeType offset = 0;
            while (offset + 2 <= length)
            {
                const SizeType total = static_cast<SizeType>(data[offset + 1]);
                if (total < 2 || offset + total > length) { break; }
                ++count;
                offset += total;
            }
            return count;
        }
    private:
        /// <summary>把字节转成便于查看的文本，不可打印字符记作点。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>文本。</returns>
        static String ToText(const Byte* data, SizeType length)
        {
            String result;
            for (SizeType index = 0; index < length; ++index)
            {
                const Byte value = data[index];
                result.PushBack(value >= 32 && value < 127 ? static_cast<char>(value) : '.');
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_RADIUSATTRIBUTEVALUE_H
