// ASL/Formats/Bzip2StreamHeader.h
// Bzip2 流头解析
#ifndef ASL_FORMATS_BZIP2STREAMHEADER_H
#define ASL_FORMATS_BZIP2STREAMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Bzip2 流头解析工具。</summary>
    class Bzip2StreamHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Bzip2StreamHeader() = delete;
        /// <summary>Bzip2 流头信息。</summary>
        struct Info
        {
            /// <summary>块大小级别（1-9）。</summary>
            UInt8 Level = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>判断数据是否为 Bzip2 流头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 4 && data[0] == 'B' && data[1] == 'Z' &&
                   data[2] == 'h' && data[3] >= '1' && data[3] <= '9';
        }
        /// <summary>解析 Bzip2 流头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Level = static_cast<UInt8>(data[3] - '0');
            info.Valid = true;
            return true;
        }
        /// <summary>返回块起始魔数。</summary>
        /// <returns>48 位魔数 0x314159265359。</returns>
        [[nodiscard]] static UInt64 BlockMagic() noexcept { return 0x314159265359ull; }
        /// <summary>返回流结束魔数。</summary>
        /// <returns>48 位魔数 0x177245385090。</returns>
        [[nodiscard]] static UInt64 EndMagic() noexcept { return 0x177245385090ull; }
        /// <summary>判断偏移处是否出现 48 位魔数（大端）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="magic">目标魔数。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesMagic(const UInt8* data, SizeType length,
                                                 SizeType offset, UInt64 magic) noexcept
        {
            if (data == nullptr || offset + 6 > length) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < 6; ++i) { value = (value << 8) | data[offset + i]; }
            return value == magic;
        }
    };
}
#endif  // ASL_FORMATS_BZIP2STREAMHEADER_H
