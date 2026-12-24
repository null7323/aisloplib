// ASL/Formats/SpdxLicense.h
// SPDX 许可证标识符
#ifndef ASL_FORMATS_SPDXLICENSE_H
#define ASL_FORMATS_SPDXLICENSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SPDX 标识符字段。</summary>
    struct SpdxLicenseInfo
    {
        /// <summary>标识符原文。</summary>
        String Id;
        /// <summary>字符集与长度是否合法。</summary>
        bool IsValid = false;
        /// <summary>是否是常见 OSI 许可。</summary>
        bool IsCommon = false;
    };

    /// <summary>SPDX 许可证标识符校验。</summary>
    /// <remarks>
    /// SPDX 短标识符由字母、数字、点与连字符组成（如 Apache-2.0、BSD-3-Clause），
    /// 不含空格与下划线。本解析器不做完整许可清单比对，只识别若干常见项。
    /// </remarks>
    class SpdxLicense final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SpdxLicense() = delete;

        /// <summary>标识符最大长度。</summary>
        static constexpr SizeType MaxLength = 64;

        /// <summary>校验标识符字符集与长度。</summary>
        /// <param name="id">标识符。</param>
        /// <returns>非空、不超长且只含 [A-Za-z0-9.-] 返回 true。</returns>
        static bool Validate(StringView id) noexcept
        {
            if (id.IsEmpty() || id.Length() > MaxLength) { return false; }
            const SizeType idLength = id.Length();
            for (SizeType index = 0; index < idLength; ++index)
            {
                const char ch = id.Data()[index];
                const bool digit = ch >= '0' && ch <= '9';
                const bool upper = ch >= 'A' && ch <= 'Z';
                const bool lower = ch >= 'a' && ch <= 'z';
                if (!digit && !upper && !lower && ch != '.' && ch != '-') { return false; }
            }
            return true;
        }

        /// <summary>判断是否是常见 OSI 许可。</summary>
        /// <param name="id">标识符。</param>
        /// <returns>属于常见列表返回 true（大小写不敏感）。</returns>
        static bool IsCommon(StringView id) noexcept
        {
            static constexpr const char* common[] = {
                "MIT", "ISC", "Apache-2.0", "BSD-2-Clause", "BSD-3-Clause",
                "GPL-2.0", "GPL-3.0", "LGPL-2.1", "LGPL-3.0", "MPL-2.0", "Unlicense"
            };
            for (SizeType slot = 0; slot < sizeof(common) / sizeof(common[0]); ++slot)
            {
                if (SameIgnoreCase(id, common[slot])) { return true; }
            }
            return false;
        }

        /// <summary>解析标识符。</summary>
        /// <param name="id">标识符。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView id, SpdxLicenseInfo& info)
        {
            if (!Validate(id)) { return false; }
            SpdxLicenseInfo result;
            result.Id = String(id);
            result.IsValid = true;
            result.IsCommon = IsCommon(id);
            info = std::move(result);
            return true;
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="text">待比较文本。</param>
        /// <param name="pattern">目标文本。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        static bool SameIgnoreCase(StringView text, const char* pattern) noexcept
        {
            SizeType index = 0;
            for (; index < text.Length(); ++index)
            {
                if (pattern[index] == '\0') { return false; }
                char left = text.Data()[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left + 32); }
                char right = pattern[index];
                if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right + 32); }
                if (left != right) { return false; }
            }
            return pattern[index] == '\0';
        }
    };
}
#endif  // ASL_FORMATS_SPDXLICENSE_H
