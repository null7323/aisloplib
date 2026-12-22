// ASL/Text/EscapeCountFast.h
// 转义需求与长度预估
#ifndef ASL_TEXT_ESCAPECOUNTFAST_H
#define ASL_TEXT_ESCAPECOUNTFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>统计需要转义的字符并预估转义后长度。</summary>
    /// <remarks>
    /// 转义通常会把 1 个字符变成 2 个（反斜杠 + 原字符），因此"先数再写"
    /// 可以一次性分配准确容量。判定把控制字符、反斜杠、引号与调用方给出的
    /// 额外字符统一覆盖，避免不同调用点各写一份逻辑而产生不一致。
    /// </remarks>
    class EscapeCountFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeCountFast() = delete;
        /// <summary>判断字符是否需要转义。</summary>
        /// <param name="value">字符。</param>
        /// <param name="extra">额外需要转义的字符集合，可为 nullptr。</param>
        /// <returns>需要转义返回 true。</returns>
        [[nodiscard]] static bool NeedsEscape(char value, const char* extra) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(value);
            if (code < 0x20 || code == 0x7F) { return true; }
            if (value == '\\' || value == '"' || value == '\'') { return true; }
            if (extra == nullptr) { return false; }
            for (const char* cursor = extra; *cursor != '\0'; ++cursor)
            {
                if (*cursor == value) { return true; }
            }
            return false;
        }
        /// <summary>统计需要转义的字符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="extra">额外需要转义的字符集合，可为 nullptr。</param>
        /// <returns>需要转义的字符个数。</returns>
        [[nodiscard]] static SizeType CountEscapes(const char* text, SizeType length,
                                                   const char* extra = nullptr) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += NeedsEscape(text[index], extra) ? 1u : 0u;
            }
            return total;
        }
        /// <summary>预估转义后的长度。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="extra">额外需要转义的字符集合，可为 nullptr。</param>
        /// <returns>转义后的字符数（每个待转义字符记两个）。</returns>
        [[nodiscard]] static SizeType EscapedLength(const char* text, SizeType length,
                                                    const char* extra = nullptr) noexcept
        {
            return length + CountEscapes(text, length, extra);
        }
        /// <summary>统计控制字符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>控制字符个数。</returns>
        [[nodiscard]] static SizeType CountControls(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const unsigned char code = static_cast<unsigned char>(text[index]);
                total += (code < 0x20 || code == 0x7F) ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_TEXT_ESCAPECOUNTFAST_H
