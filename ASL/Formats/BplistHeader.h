// ASL/Formats/BplistHeader.h
// Apple 二进制 plist 头解析
#ifndef ASL_FORMATS_BPLISTHEADER_H
#define ASL_FORMATS_BPLISTHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Apple 二进制 plist 头解析内核。</summary>
    class BplistHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BplistHeader() = delete;
        /// <summary>检查 bplist00 魔数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            for (SizeType i = 0; i < 8; ++i)
            {
                const char expected = (i < 7) ? "bplist0"[i] : '0';
                if (data[i] != static_cast<UInt8>(expected)) { return false; }
            }
            return true;
        }
        /// <summary>解析末尾 32 字节 trailer 字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offsetSize">输出偏移字节宽。</param>
        /// <param name="objectCount">输出对象数。</param>
        /// <param name="topObject">输出根对象下标。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseTrailer(const UInt8* data, SizeType length, UInt8& offsetSize, UInt64& objectCount, UInt64& topObject) noexcept
        {
            if (!IsValid(data, length) || length < 40) { return false; }
            const UInt8* t = data + length - 32;
            offsetSize = t[6];
            objectCount = 0; topObject = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                objectCount = (objectCount << 8) | t[12 + i];
                topObject = (topObject << 8) | t[20 + i];
            }
            return offsetSize >= 1 && offsetSize <= 8;
        }
        /// <summary>读取大端无符号整数（1..8 字节）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="width">字节宽。</param>
        /// <returns>读取值，宽度非法返回 0。</returns>
        [[nodiscard]] static UInt64 ReadBeInt(const UInt8* data, SizeType width) noexcept
        {
            if (width == 0 || width > 8) { return 0; }
            UInt64 value = 0;
            for (SizeType i = 0; i < width; ++i) { value = (value << 8) | data[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_BPLISTHEADER_H
