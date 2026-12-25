// ASL/Runtime/SecondsFormat.h
// 秒时长格式
#ifndef ASL_RUNTIME_SECONDSFORMAT_H
#define ASL_RUNTIME_SECONDSFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>秒时长格式。</summary>
    class SecondsFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SecondsFormat() = delete;
        /// <summary>把数值格式化为以 s 结尾的时长文本。</summary>
        /// <param name="value">数值。</param>
        /// <returns>时长文本。</returns>
        [[nodiscard]] static String Format(UInt64 value) noexcept
        {
                char buffer[32] = {};
                SizeType used = 0;
                do { buffer[used++] = static_cast<char>('0' + value % 10ull); value /= 10ull; } while (value != 0);
                for (SizeType i = 0; i < used / 2; ++i)
                {
                    const char swap = buffer[i]; buffer[i] = buffer[used - 1 - i]; buffer[used - 1 - i] = swap;
                }
                static const char kUnit[] = "s";
                for (SizeType k = 0; k < 1u; ++k) { buffer[used++] = kUnit[k]; }
                return String(buffer, used);
        }
        /// <summary>解析以 s 结尾的时长文本；非法返回 0。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>解析数值。</returns>
        [[nodiscard]] static UInt64 Parse(StringView text) noexcept
        {
                if (text.Length() <= 1u || text.SubView(text.Length() - 1u) != StringView("s")) { return 0; }
                UInt64 value = 0;
                for (SizeType i = 0; i + 1u < text.Length(); ++i)
                {
                    if (text[i] < '0' || text[i] > '9') { return 0; }
                    value = value * 10ull + static_cast<UInt64>(text[i] - '0');
                }
                return value;
        }
        /// <summary>把本单位的数值换算为毫秒。</summary>
        /// <param name="value">本单位的数值。</param>
        /// <returns>毫秒数。</returns>
        [[nodiscard]] static UInt64 ToMillis(UInt64 value) noexcept
        {
            return value * 1000ull;
        }
        /// <summary>判定文本是否以本单位后缀结尾。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>后缀匹配返回 true。</returns>
        [[nodiscard]] static bool TryUnit(StringView text) noexcept
        {
            return text.Length() >= 1u && text.SubView(text.Length() - 1u) == StringView("s");
        }
    };
}
#endif  // ASL_RUNTIME_SECONDSFORMAT_H
