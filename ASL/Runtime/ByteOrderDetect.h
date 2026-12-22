// ASL/Runtime/ByteOrderDetect.h
// 运行期字节序探测与转换
#ifndef ASL_RUNTIME_BYTEORDERDETECT_H
#define ASL_RUNTIME_BYTEORDERDETECT_H
#include "../Core/Types.h"
namespace ASL::Runtime
{
    /// <summary>运行期字节序探测与主机序转换。</summary>
    /// <remarks>
    /// 探测用 16 位常量在内存中的首字节判断，不依赖编译期宏；
    /// 转换函数在探测为小端时执行位翻转，否则原样返回。
    /// </remarks>
    class ByteOrderDetect final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteOrderDetect() = delete;
        /// <summary>是否小端主机。</summary>
        /// <returns>小端返回 true。</returns>
        [[nodiscard]] static bool IsLittleEndian() noexcept
        {
            const UInt16 probe = 0x0001;
            const Byte* bytes = reinterpret_cast<const Byte*>(&probe);
            return bytes[0] == 1;
        }
        /// <summary>16 位字节翻转。</summary>
        /// <param name="value">输入。</param>
        /// <returns>翻转后的值。</returns>
        [[nodiscard]] static UInt16 Swap16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((value >> 8) | (value << 8));
        }
        /// <summary>32 位字节翻转。</summary>
        /// <param name="value">输入。</param>
        /// <returns>翻转后的值。</returns>
        [[nodiscard]] static UInt32 Swap32(UInt32 value) noexcept
        {
            return ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8)
                | ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
        }
        /// <summary>64 位字节翻转。</summary>
        /// <param name="value">输入。</param>
        /// <returns>翻转后的值。</returns>
        [[nodiscard]] static UInt64 Swap64(UInt64 value) noexcept
        {
            return (static_cast<UInt64>(Swap32(static_cast<UInt32>(value & 0xFFFFFFFFu))) << 32)
                | Swap32(static_cast<UInt32>(value >> 32));
        }
        /// <summary>主机序转小端。</summary>
        /// <param name="value">主机序值。</param>
        /// <returns>小端表示。</returns>
        [[nodiscard]] static UInt32 ToLittleEndian(UInt32 value) noexcept
        {
            return IsLittleEndian() ? value : Swap32(value);
        }
        /// <summary>小端转主机序。</summary>
        /// <param name="value">小端值。</param>
        /// <returns>主机序值。</returns>
        [[nodiscard]] static UInt32 FromLittleEndian(UInt32 value) noexcept
        {
            return ToLittleEndian(value);
        }
        /// <summary>主机序转大端。</summary>
        /// <param name="value">主机序值。</param>
        /// <returns>大端表示。</returns>
        [[nodiscard]] static UInt32 ToBigEndian(UInt32 value) noexcept
        {
            return IsLittleEndian() ? Swap32(value) : value;
        }
        /// <summary>大端转主机序。</summary>
        /// <param name="value">大端值。</param>
        /// <returns>主机序值。</returns>
        [[nodiscard]] static UInt32 FromBigEndian(UInt32 value) noexcept
        {
            return ToBigEndian(value);
        }
        /// <summary>从字节序列推测字节序（以 0x0102 为例）。</summary>
        /// <param name="bytes">至少 2 字节。</param>
        /// <param name="count">字节数。</param>
        /// <returns>0 未知，1 小端，2 大端。</returns>
        [[nodiscard]] static int Classify(const Byte* bytes, SizeType count) noexcept
        {
            if (bytes == nullptr || count < 2) { return 0; }
            if (bytes[0] == 0x02 && bytes[1] == 0x01) { return 1; }
            if (bytes[0] == 0x01 && bytes[1] == 0x02) { return 2; }
            return 0;
        }
    };
}
#endif  // ASL_RUNTIME_BYTEORDERDETECT_H
