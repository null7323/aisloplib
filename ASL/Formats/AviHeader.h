// ASL/Formats/AviHeader.h
// RIFF AVI 文件头
#ifndef ASL_FORMATS_AVIHEADER_H
#define ASL_FORMATS_AVIHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AVI 文件头字段。</summary>
    struct AviHeaderFields
    {
        /// <summary>是否命中 RIFF 标识。</summary>
        bool HasRiff = false;
        /// <summary>RIFF 长度字段（文件字节数减 8）。</summary>
        UInt32 RiffSize = 0;
        /// <summary>表单类型 FourCC（应为 "AVI "）。</summary>
        String FormType;
    };

    /// <summary>AVI 文件头解析器。</summary>
    /// <remarks>
    /// 文件以 "RIFF" + 4 字节小端长度 + "AVI " 开头，之后是 LIST hdrl 等块。
    /// 长度字段只覆盖表单类型与其后的块体，因此文件总长等于该值加 8。
    /// 本类只解析 12 字节外层头，不深入块结构。
    /// </remarks>
    class AviHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AviHeader() = delete;
        /// <summary>外层头字节数。</summary>
        static constexpr SizeType HeaderSize = 12;
        /// <summary>判断是否为 AVI 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>RIFF 与 AVI 标识都匹配返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            return Matches(data, "RIFF", 4) && Matches(data + 8, "AVI ", 4);
        }
        /// <summary>解析 AVI 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AviHeaderFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            AviHeaderFields result;
            result.HasRiff = true;
            result.RiffSize = static_cast<UInt32>(data[4]) |
                              (static_cast<UInt32>(data[5]) << 8) |
                              (static_cast<UInt32>(data[6]) << 16) |
                              (static_cast<UInt32>(data[7]) << 24);
            for (SizeType index = 8; index < 12; ++index)
            {
                result.FormType.PushBack(static_cast<char>(data[index]));
            }
            fields = std::move(result);
            return true;
        }
        /// <summary>求文件总长度。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>RIFF 长度加 8。</returns>
        [[nodiscard]] static UInt64 TotalFileSize(const AviHeaderFields& fields) noexcept
        {
            return static_cast<UInt64>(fields.RiffSize) + 8u;
        }
    private:
        /// <summary>比较字节缓冲与 ASCII 文本。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="text">待比较文本。</param>
        /// <param name="length">比较长度。</param>
        /// <returns>完全相同返回 true。</returns>
        static bool Matches(const Byte* data, const char* text, SizeType length) noexcept
        {
            for (SizeType index = 0; index < length; ++index)
            {
                if (data[index] != static_cast<Byte>(text[index])) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_AVIHEADER_H
