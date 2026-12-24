// ASL/Formats/MagicScanKernels.h
// 文件魔数快速识别内核
#ifndef ASL_FORMATS_MAGICSCANKERNELS_H
#define ASL_FORMATS_MAGICSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>文件魔数快速识别内核内核。</summary>
    class MagicScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MagicScanKernels() = delete;
        /// <summary>在指定偏移匹配魔数字节序列。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="magic">魔数字节。</param>
        /// <param name="magicLength">魔数长度。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchAt(const UInt8* data, SizeType length, const UInt8* magic, SizeType magicLength, SizeType offset) noexcept
        {
            if (magicLength == 0 || offset > length || magicLength > length - offset) { return false; }
            for (SizeType i = 0; i < magicLength; ++i)
            {
                if (data[offset + i] != magic[i]) { return false; }
            }
            return true;
        }
        /// <summary>安全读取小端 16 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>读取值，越界返回 0。</returns>
        [[nodiscard]] static UInt16 ReadLe16(const UInt8* data, SizeType length, SizeType offset) noexcept
        {
            if (offset + 2 > length) { return 0; }
            return static_cast<UInt16>(static_cast<UInt16>(data[offset]) |
                                       (static_cast<UInt16>(data[offset + 1]) << 8));
        }
        /// <summary>安全读取大端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>读取值，越界返回 0。</returns>
        [[nodiscard]] static UInt32 ReadBe32(const UInt8* data, SizeType length, SizeType offset) noexcept
        {
            if (offset > length || length - offset < 4) { return 0; }
            return (static_cast<UInt32>(data[offset]) << 24) |
                   (static_cast<UInt32>(data[offset + 1]) << 16) |
                   (static_cast<UInt32>(data[offset + 2]) << 8) |
                   static_cast<UInt32>(data[offset + 3]);
        }
        /// <summary>识别常见容器魔数（1=PNG、2=ZIP、3=GIF、4=PDF、5=WASM、0=未知）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>格式编号或 0。</returns>
        [[nodiscard]] static int Identify(const UInt8* data, SizeType length) noexcept
        {
            static const UInt8 png[8] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
            static const UInt8 zip[4] = { 'P', 'K', 0x03, 0x04 };
            static const UInt8 gif[6] = { 'G', 'I', 'F', '8', '9', 'a' };
            static const UInt8 pdf[5] = { '%', 'P', 'D', 'F', '-' };
            static const UInt8 wasm[4] = { 0x00, 'a', 's', 'm' };
            if (MatchAt(data, length, png, 8, 0)) { return 1; }
            if (MatchAt(data, length, zip, 4, 0)) { return 2; }
            if (MatchAt(data, length, gif, 6, 0)) { return 3; }
            if (MatchAt(data, length, pdf, 5, 0)) { return 4; }
            if (MatchAt(data, length, wasm, 4, 0)) { return 5; }
            return 0;
        }
    };
}
#endif  // ASL_FORMATS_MAGICSCANKERNELS_H
