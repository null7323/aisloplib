// ASL/Formats/LhaHeader.h
// LHA/LZH 归档头基础解析
#ifndef ASL_FORMATS_LHAHEADER_H
#define ASL_FORMATS_LHAHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>LHA/LZH 归档头基础解析内核。</summary>
    class LhaHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LhaHeader() = delete;
        /// <summary>读取 LHA 头长度字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>头长度，非法返回 0。</returns>
        [[nodiscard]] static SizeType HeaderSize(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return 0; }
            const SizeType size = data[0];
            return (size >= 20 && size <= length) ? size : 0;
        }
        /// <summary>校验 LHA 头基本结构。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            const SizeType size = HeaderSize(data, length);
            if (size < 24) { return false; }
            return data[2] == '-' && data[3] == 'l' && data[4] == 'h';
        }
        /// <summary>解析 level 0 头文件字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="packedSize">输出压缩大小。</param>
        /// <param name="originalSize">输出原始大小。</param>
        /// <param name="name">输出文件名视图。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseLevel0(const UInt8* data, SizeType length, UInt32& packedSize, UInt32& originalSize, StringView& name) noexcept
        {
            if (!IsValid(data, length) || data[1] != 0) { return false; }
            packedSize = 0; originalSize = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                packedSize |= static_cast<UInt32>(data[7 + i]) << (8 * i);
                originalSize |= static_cast<UInt32>(data[11 + i]) << (8 * i);
            }
            const SizeType nlen = data[21];
            if (22 + nlen > HeaderSize(data, length)) { return false; }
            name = StringView(reinterpret_cast<const char*>(data + 22), nlen);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_LHAHEADER_H
