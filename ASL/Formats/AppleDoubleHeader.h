// ASL/Formats/AppleDoubleHeader.h
// AppleDouble 资源分叉头解析
#ifndef ASL_FORMATS_APPLEDOUBLEHEADER_H
#define ASL_FORMATS_APPLEDOUBLEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AppleDouble 资源分叉头解析内核。</summary>
    class AppleDoubleHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AppleDoubleHeader() = delete;
        /// <summary>返回 AppleDouble 魔数。</summary>
        /// <returns>魔数 0x00051607。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept
        {
            return 0x00051607u;
        }
        /// <summary>判断是否为 AppleDouble 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 26) { return false; }
            const UInt32 magic = (static_cast<UInt32>(data[0]) << 24) |
                                 (static_cast<UInt32>(data[1]) << 16) |
                                 (static_cast<UInt32>(data[2]) << 8) |
                                 static_cast<UInt32>(data[3]);
            return magic == Magic();
        }
        /// <summary>读取指定目录项。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">目录项序号。</param>
        /// <param name="entryId">输出项 ID。</param>
        /// <param name="offset">输出偏移。</param>
        /// <param name="size">输出长度。</param>
        /// <returns>目录项存在返回 true。</returns>
        [[nodiscard]] static bool EntryAt(const UInt8* data, SizeType length, SizeType index, UInt32& entryId, UInt32& offset, UInt32& size) noexcept
        {
            if (!IsValid(data, length)) { return false; }
            const UInt16 count = static_cast<UInt16>((static_cast<UInt16>(data[24]) << 8) | data[25]);
            if (index >= count || length < 26 + (index + 1) * 12) { return false; }
            const SizeType p = 26 + index * 12;
            entryId = (static_cast<UInt32>(data[p]) << 24) | (static_cast<UInt32>(data[p + 1]) << 16) |
                      (static_cast<UInt32>(data[p + 2]) << 8) | data[p + 3];
            offset = (static_cast<UInt32>(data[p + 4]) << 24) | (static_cast<UInt32>(data[p + 5]) << 16) |
                     (static_cast<UInt32>(data[p + 6]) << 8) | data[p + 7];
            size = (static_cast<UInt32>(data[p + 8]) << 24) | (static_cast<UInt32>(data[p + 9]) << 16) |
                   (static_cast<UInt32>(data[p + 10]) << 8) | data[p + 11];
            return true;
        }
    };
}
#endif  // ASL_FORMATS_APPLEDOUBLEHEADER_H
