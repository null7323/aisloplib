// ASL/Formats/AmrHeader.h
// AMR-NB / AMR-WB 魔数头
#ifndef ASL_FORMATS_AMRHEADER_H
#define ASL_FORMATS_AMRHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AMR 文件头字段。</summary>
    struct AmrHeaderFields
    {
        /// <summary>是否宽带（AMR-WB）。</summary>
        bool Wideband = false;
        /// <summary>头部字节数：窄带 6，宽带 9。</summary>
        SizeType HeaderSize = 0;
        /// <summary>魔数原文（含结尾换行）。</summary>
        String Magic;
    };

    /// <summary>AMR 文件头解析器。</summary>
    /// <remarks>
    /// AMR-NB 文件以 "#!AMR\n" 开头，AMR-WB 以 "#!AMR-WB\n" 开头。
    /// 两者共同前缀是 "#!AMR"，只有区分宽带时才继续看 "-WB\n"。
    /// 魔数之后是一个接一个的帧，每帧以 1 字节帧头（含帧类型与填充位）开始。
    /// </remarks>
    class AmrHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AmrHeader() = delete;
        /// <summary>判断是否为 AMR 魔数头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>命中魔数返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 6) { return false; }
            if (!Matches(data, "#!AMR", 5)) { return false; }
            if (data[5] == '\n') { return true; }
            return length >= 9 && data[5] == '-' && data[6] == 'W' && data[7] == 'B' && data[8] == '\n';
        }
        /// <summary>解析 AMR 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>命中魔数返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AmrHeaderFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            AmrHeaderFields result;
            result.Wideband = data[5] != '\n';
            result.HeaderSize = result.Wideband ? 9 : 6;
            for (SizeType index = 0; index < result.HeaderSize; ++index)
            {
                result.Magic.PushBack(static_cast<char>(data[index]));
            }
            fields = std::move(result);
            return true;
        }
        /// <summary>求魔数字节数。</summary>
        /// <param name="wideband">是否宽带。</param>
        /// <returns>窄带返回 6，宽带返回 9。</returns>
        [[nodiscard]] static SizeType HeaderBytes(bool wideband) noexcept
        {
            return wideband ? 9 : 6;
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
#endif  // ASL_FORMATS_AMRHEADER_H
