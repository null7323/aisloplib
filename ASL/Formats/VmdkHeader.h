// ASL/Formats/VmdkHeader.h
// VMDK 稀疏头解析
#ifndef ASL_FORMATS_VMDKHEADER_H
#define ASL_FORMATS_VMDKHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>VMDK 稀疏头解析工具。</summary>
    class VmdkHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VmdkHeader() = delete;
        /// <summary>VMDK 稀疏头信息。</summary>
        struct Info
        {
            /// <summary>版本号。</summary>
            UInt32 Version = 0;
            /// <summary>标志位。</summary>
            UInt32 Flags = 0;
            /// <summary>容量扇区数。</summary>
            UInt64 CapacitySectors = 0;
            /// <summary>粒度字节数。</summary>
            UInt64 GrainSize = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>判断数据是否为 VMDK 稀疏头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 72) { return false; }
            return data[0] == 'K' && data[1] == 'D' && data[2] == 'M' && data[3] == 'V';
        }
        /// <summary>解析 VMDK 稀疏头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Version = Read32LE(data + 4);
            info.Flags = Read32LE(data + 8);
            info.CapacitySectors = Read64LE(data + 12);
            info.GrainSize = Read64LE(data + 20);
            info.Valid = true;
            return true;
        }
        /// <summary>把容量扇区数换算为字节数。</summary>
        /// <param name="info">已解析的头信息。</param>
        /// <returns>容量字节数。</returns>
        [[nodiscard]] static UInt64 CapacityBytes(const Info& info) noexcept
        {
            return info.CapacitySectors * 512ull;
        }
    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
        /// <summary>读取小端 64 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt64 Read64LE(const UInt8* data) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | data[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_VMDKHEADER_H
