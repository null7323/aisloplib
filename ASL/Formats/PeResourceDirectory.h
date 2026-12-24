// ASL/Formats/PeResourceDirectory.h
// PE 资源目录表解析
#ifndef ASL_FORMATS_PERESOURCEDIRECTORY_H
#define ASL_FORMATS_PERESOURCEDIRECTORY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PE 资源目录表解析内核。</summary>
    class PeResourceDirectory final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PeResourceDirectory() = delete;
        /// <summary>读取小端 32 位字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="offset">偏移。</param>
        /// <returns>字段值。</returns>
        [[nodiscard]] static UInt32 ReadLe32(const UInt8* data, SizeType offset) noexcept
        {
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8) |
                   (static_cast<UInt32>(data[offset + 2]) << 16) |
                   (static_cast<UInt32>(data[offset + 3]) << 24);
        }
        /// <summary>读取命名与 ID 条目数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="named">输出命名条目数。</param>
        /// <param name="idEntries">输出 ID 条目数。</param>
        /// <returns>长度合法返回 true。</returns>
        [[nodiscard]] static bool Counts(const UInt8* data, SizeType length, UInt32& named, UInt32& idEntries) noexcept
        {
            if (data == nullptr || length < 16) { return false; }
            named = static_cast<UInt16>(data[12] | (static_cast<UInt16>(data[13]) << 8));
            idEntries = static_cast<UInt16>(data[14] | (static_cast<UInt16>(data[15]) << 8));
            return named + idEntries <= (length - 16) / 8;
        }
        /// <summary>读取指定资源目录条目。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">条目序号。</param>
        /// <param name="nameOrId">输出名称 RVA 或整数 ID。</param>
        /// <param name="offsetToData">输出数据/子目录 RVA。</param>
        /// <returns>条目存在返回 true。</returns>
        [[nodiscard]] static bool EntryAt(const UInt8* data, SizeType length, SizeType index, UInt32& nameOrId, UInt32& offsetToData) noexcept
        {
            UInt32 named = 0, ids = 0;
            if (!Counts(data, length, named, ids)) { return false; }
            if (index >= named + ids) { return false; }
            const SizeType p = 16 + index * 8;
            nameOrId = ReadLe32(data, p);
            offsetToData = ReadLe32(data, p + 4);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_PERESOURCEDIRECTORY_H
