// ASL/Formats/MachoLoadCommand.h
// Mach-O 加载命令基础解析
#ifndef ASL_FORMATS_MACHOLOADCOMMAND_H
#define ASL_FORMATS_MACHOLOADCOMMAND_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Mach-O 加载命令基础解析内核。</summary>
    class MachoLoadCommand final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MachoLoadCommand() = delete;
        /// <summary>读取小端 32 位值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="offset">偏移。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 ReadLe32(const UInt8* data, SizeType offset) noexcept
        {
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8) |
                   (static_cast<UInt32>(data[offset + 2]) << 16) |
                   (static_cast<UInt32>(data[offset + 3]) << 24);
        }
        /// <summary>读取加载命令头部。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="command">输出命令号。</param>
        /// <param name="size">输出命令总长度。</param>
        /// <returns>长度合法返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, UInt32& command, UInt32& size) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            command = ReadLe32(data, 0);
            size = ReadLe32(data, 4);
            return size >= 8 && size <= length && (size % 4) == 0;
        }
        /// <summary>读取 LC_LOAD_DYLIB 名称偏移。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="nameOffset">输出名称偏移。</param>
        /// <returns>命令与长度合法返回 true。</returns>
        [[nodiscard]] static bool DylibNameOffset(const UInt8* data, SizeType length, UInt32& nameOffset) noexcept
        {
            if (data == nullptr || length < 24) { return false; }
            const UInt32 cmd = ReadLe32(data, 0);
            const UInt32 size = ReadLe32(data, 4);
            if (cmd != 0xCu || size < 24 || size > length) { return false; }
            nameOffset = ReadLe32(data, 8);
            return nameOffset >= 24 && nameOffset < size;
        }
    };
}
#endif  // ASL_FORMATS_MACHOLOADCOMMAND_H
