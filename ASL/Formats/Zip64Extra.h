// ASL/Formats/Zip64Extra.h
// ZIP 扩展字段（Zip64 与自定义头）
#ifndef ASL_FORMATS_ZIP64EXTRA_H
#define ASL_FORMATS_ZIP64EXTRA_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>Zip64 扩展字段内容。</summary>
    struct Zip64Extra
    {
        /// <summary>是否存在 Zip64 扩展字段。</summary>
        bool Present = false;
        /// <summary>原始（未压缩）大小。</summary>
        UInt64 UncompressedSize = 0;
        /// <summary>压缩后大小。</summary>
        UInt64 CompressedSize = 0;
        /// <summary>本地文件头偏移。</summary>
        UInt64 LocalHeaderOffset = 0;
        /// <summary>起始分卷号。</summary>
        UInt32 DiskStart = 0;
    };

    /// <summary>ZIP 扩展字段解析器。</summary>
    /// <remarks>
    /// 扩展区是一串"2 字节 ID + 2 字节长度 + 载荷"，Zip64 的 ID 是 0x0001。
    /// 其载荷只填"原头部里被置为 0xFFFFFFFF 的字段"，且顺序固定，
    /// 因此按顺序消费 8 字节即可，遇到长度不足就停止，不会越界。
    /// </remarks>
    class Zip64ExtraParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Zip64ExtraParser() = delete;
        /// <summary>在扩展区中查找 Zip64 字段。</summary>
        /// <param name="data">扩展区字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="extra">输出内容。</param>
        /// <returns>找到 Zip64 字段返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Zip64Extra& extra)
        {
            Zip64Extra result;
            SizeType cursor = 0;
            while (cursor + 4 <= length)
            {
                const UInt16 id = ReadUInt16(data + cursor);
                const UInt16 size = ReadUInt16(data + cursor + 2);
                cursor += 4;
                if (cursor + size > length) { break; }
                if (id == 0x0001)
                {
                    result.Present = true;
                    SizeType inner = cursor;
                    const SizeType end = cursor + size;
                    if (inner + 8 <= end)
                    {
                        result.UncompressedSize = ReadUInt64(data + inner);
                        inner += 8;
                    }
                    if (inner + 8 <= end)
                    {
                        result.CompressedSize = ReadUInt64(data + inner);
                        inner += 8;
                    }
                    if (inner + 8 <= end)
                    {
                        result.LocalHeaderOffset = ReadUInt64(data + inner);
                        inner += 8;
                    }
                    if (inner + 4 <= end)
                    {
                        result.DiskStart = static_cast<UInt32>(ReadUInt32(data + inner));
                    }
                    break;
                }
                cursor += size;
            }
            extra = result;
            return extra.Present;
        }
        /// <summary>统计扩展字段个数。</summary>
        /// <param name="data">扩展区字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>字段个数。</returns>
        [[nodiscard]] static SizeType Count(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType cursor = 0;
            SizeType total = 0;
            while (cursor + 4 <= length)
            {
                const UInt16 size = ReadUInt16(data + cursor + 2);
                cursor += 4 + size;
                ++total;
                if (cursor > length) { break; }
            }
            return total;
        }
    private:
        /// <summary>读取小端 16 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       (static_cast<UInt16>(data[1]) << 8));
        }
        /// <summary>读取小端 32 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
        /// <summary>读取小端 64 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt64 ReadUInt64(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                value |= static_cast<UInt64>(data[index]) << (index * 8);
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ZIP64EXTRA_H
