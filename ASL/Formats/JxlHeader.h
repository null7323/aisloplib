// ASL/Formats/JxlHeader.h
// JPEG XL 容器签名与首个 box
#ifndef ASL_FORMATS_JXLHEADER_H
#define ASL_FORMATS_JXLHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JPEG XL 文件头字段。</summary>
    struct JxlHeaderInfo
    {
        /// <summary>是否为容器（盒式）格式。</summary>
        bool IsContainer = false;
        /// <summary>是否为裸码流。</summary>
        bool IsBareStream = false;
        /// <summary>首个 box 类型（容器格式有效，如 jxlc、jxlp）。</summary>
        String BoxType;
        /// <summary>首个 box 长度（不含签名的 4 字节大端值）。</summary>
        UInt32 BoxLength = 0;
    };

    /// <summary>JPEG XL 文件头解析器。</summary>
    /// <remarks>
    /// 容器签名 12 字节：00 00 00 0C 'J' 'X' 'L' ' ' 0D 0A 87 0A，之后是标准
    /// ISOBMFF box（4 字节长度加 4 字节类型）。裸码流仅以 0xFF 0x0A 开头。
    /// </remarks>
    class JxlHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JxlHeader() = delete;

        /// <summary>解析文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, JxlHeaderInfo& info)
        {
            info = JxlHeaderInfo();
            if (data == nullptr || length < 2) { return false; }
            if (data[0] == 0xFF && data[1] == 0x0A)
            {
                info.IsBareStream = true;
                return true;
            }
            if (!HasSignature(data, length)) { return false; }
            info.IsContainer = true;
            if (length < 20) { return true; }
            info.BoxLength = (static_cast<UInt32>(data[12]) << 24) | (static_cast<UInt32>(data[13]) << 16)
                           | (static_cast<UInt32>(data[14]) << 8) | static_cast<UInt32>(data[15]);
            String type;
            for (SizeType index = 16; index < 20; ++index)
            {
                type.PushBack(static_cast<char>(data[index]));
            }
            info.BoxType = std::move(type);
            return true;
        }

        /// <summary>判断是否为容器签名。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>12 字节签名全部匹配返回 true。</returns>
        [[nodiscard]] static bool HasSignature(const Byte* data, SizeType length) noexcept
        {
            static constexpr Byte signature[12] = {
                0x00, 0x00, 0x00, 0x0C, 'J', 'X', 'L', ' ', 0x0D, 0x0A, 0x87, 0x0A
            };
            if (data == nullptr || length < 12) { return false; }
            for (SizeType index = 0; index < 12; ++index)
            {
                if (data[index] != signature[index]) { return false; }
            }
            return true;
        }

        /// <summary>判断 box 类型是否承载码流。</summary>
        /// <param name="type">box 类型。</param>
        /// <returns>类型为 jxlc、jxlp 或 jxll 返回 true。</returns>
        [[nodiscard]] static bool IsCodestreamBox(StringView type) noexcept
        {
            return type == StringView("jxlc") || type == StringView("jxlp")
                || type == StringView("jxll");
        }
    };
}
#endif  // ASL_FORMATS_JXLHEADER_H
