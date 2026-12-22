// ASL/Formats/Zip64.h
// ZIP64 尾部记录与额外字段
#ifndef ASL_FORMATS_ZIP64_H
#define ASL_FORMATS_ZIP64_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>ZIP64 尾部记录摘要。</summary>
    struct Zip64EndRecord
    {
        /// <summary>签名 0x06064B50 是否匹配。</summary>
        bool HasSignature = false;
        /// <summary>记录大小。</summary>
        UInt64 RecordSize = 0;
        /// <summary>此记录的条目总数。</summary>
        UInt64 TotalEntries = 0;
        /// <summary>中央目录大小。</summary>
        UInt64 CentralDirectorySize = 0;
        /// <summary>中央目录起始偏移。</summary>
        UInt64 CentralDirectoryOffset = 0;
    };

    /// <summary>ZIP64 解析器。</summary>
    class Zip64 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Zip64() = delete;
        /// <summary>ZIP64 尾部记录签名。</summary>
        static constexpr UInt32 EndSignature = 0x06064B50u;
        /// <summary>ZIP64 定位器签名。</summary>
        static constexpr UInt32 LocatorSignature = 0x07064B50u;
        /// <summary>解析 ZIP64 尾部记录。</summary>
        /// <param name="data">数据（从记录签名开始）。</param>
        /// <param name="count">字节数。</param>
        /// <param name="record">输出摘要。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool ParseEnd(const Byte* data, SizeType count, Zip64EndRecord& record) noexcept
        {
            record = Zip64EndRecord();
            if (data == nullptr || count < 56) { return false; }
            if (Read32(data) != EndSignature) { return false; }
            record.HasSignature = true;
            record.RecordSize = Read64(data + 4);
            record.TotalEntries = Read64(data + 32);
            record.CentralDirectorySize = Read64(data + 40);
            record.CentralDirectoryOffset = Read64(data + 48);
            return true;
        }
        /// <summary>从定位器读取尾部记录偏移。</summary>
        /// <param name="data">定位器数据（20 字节）。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">输出尾部记录绝对偏移。</param>
        /// <param name="disk">输出磁盘号。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool ParseLocator(const Byte* data, SizeType count, UInt64& offset,
                                 UInt32& disk) noexcept
        {
            offset = 0;
            disk = 0;
            if (data == nullptr || count < 20) { return false; }
            if (Read32(data) != LocatorSignature) { return false; }
            disk = Read32(data + 4);
            offset = Read64(data + 8);
            return true;
        }
        /// <summary>判断是否含 ZIP64 额外字段（头部 ID 0x0001）。</summary>
        /// <param name="extra">额外字段数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>含 ZIP64 返回 true。</returns>
        [[nodiscard]] static bool HasZip64Extra(const Byte* extra, SizeType count) noexcept
        {
            if (extra == nullptr) { return false; }
            SizeType offset = 0;
            while (offset + 4 <= count)
            {
                const UInt16 id = static_cast<UInt16>(extra[offset] | (extra[offset + 1] << 8));
                const UInt16 size = static_cast<UInt16>(extra[offset + 2] | (extra[offset + 3] << 8));
                if (id == 0x0001) { return true; }
                offset += 4 + size;
            }
            return false;
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读 64 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            return static_cast<UInt64>(Read32(source))
                | (static_cast<UInt64>(Read32(source + 4)) << 32);
        }
    };
}
#endif  // ASL_FORMATS_ZIP64_H
