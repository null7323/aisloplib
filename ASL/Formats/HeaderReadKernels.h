// ASL/Formats/HeaderReadKernels.h
// 二进制头读取内核
#ifndef ASL_FORMATS_HEADERREADKERNELS_H
#define ASL_FORMATS_HEADERREADKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>二进制头读取内核工具。</summary>
    class HeaderReadKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderReadKernels() = delete;
        /// <summary>读取大端 16 位无符号整数。</summary>
        /// <param name="data">至少 2 字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt16 ReadU16BE(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
        /// <summary>读取大端 32 位无符号整数。</summary>
        /// <param name="data">至少 4 字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 ReadU32BE(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
        /// <summary>读取小端 32 位无符号整数。</summary>
        /// <param name="data">至少 4 字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 ReadU32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
        /// <summary>比较缓冲区前缀与魔数字节。</summary>
        /// <param name="data">输入缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="magic">魔数字节。</param>
        /// <param name="magicLength">魔数长度。</param>
        /// <returns>前缀一致返回 true。</returns>
        [[nodiscard]] static bool MagicEquals(const UInt8* data, SizeType length,
                                                const UInt8* magic, SizeType magicLength) noexcept
        {
            if (magicLength == 0) { return true; }
            if (data == nullptr || magic == nullptr || magicLength > length) { return false; }
            for (SizeType i = 0; i < magicLength; ++i)
            {
                if (data[i] != magic[i]) { return false; }
            }
            return true;
        }
        /// <summary>判断文本是否全部由可打印 ASCII 组成。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全部可打印（含空串）返回 true。</returns>
        [[nodiscard]] static bool IsPrintableAscii(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch < 0x20u || ch > 0x7Eu) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_HEADERREADKERNELS_H
