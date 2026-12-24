// ASL/Formats/OpenLocationCode.h
// Plus Code（开放位置代码）的结构校验
#ifndef ASL_FORMATS_OPENLOCATIONCODE_H
#define ASL_FORMATS_OPENLOCATIONCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Plus Code 拆解结果。</summary>
    struct OpenLocationFields
    {
        /// <summary>规范化后的代码（大写，保留加号）。</summary>
        String Code;
        /// <summary>加号所在下标。</summary>
        SizeType SeparatorIndex = 0;
        /// <summary>是否为完整代码（加号前恰好 8 位）。</summary>
        bool IsFull = false;
        /// <summary>加号之前的字符个数。</summary>
        SizeType PrefixLength = 0;
    };

    /// <summary>Plus Code 解析器。</summary>
    /// <remarks>
    /// 开放位置代码用 20 个字符（2 至 9 与 C、F、G、H、J、M、P、Q、R、
    /// V、W、X）描述一块矩形区域，第 9 个字符位置固定为加号，形如
    /// 8FVC9G8F+6W。加号前 8 位为完整代码，短代码则省略前面的高位，
    /// 需要配合参考点才能还原绝对位置。
    /// </remarks>
    class OpenLocationCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpenLocationCode() = delete;
        /// <summary>解析 Plus Code。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>代码结构合法时返回 true。</returns>
        static bool Parse(StringView code, OpenLocationFields& fields)
        {
            if (!Validate(code)) { return false; }
            OpenLocationFields result;
            result.Code = String(code);
            result.SeparatorIndex = SeparatorIndex(code);
            result.PrefixLength = result.SeparatorIndex;
            result.IsFull = result.SeparatorIndex == 8;
            fields = std::move(result);
            return true;
        }
        /// <summary>校验 Plus Code 结构。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>含且仅含一个加号、其余字符均在字符表内时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            const SizeType separator = SeparatorIndex(code);
            if (separator == StringView::NPos) { return false; }
            if (separator < 2) { return false; }
            const SizeType tail = code.Length() - separator - 1;
            if (tail != 0 && tail < 2) { return false; }
            if (tail > 1 && tail % 2 == 1) { return false; }
            const SizeType codeLength = code.Length();
            for (SizeType index = 0; index < codeLength; ++index)
            {
                if (index == separator) { continue; }
                if (!IsInAlphabet(code.Data()[index])) { return false; }
            }
            return true;
        }
        /// <summary>查找加号下标。</summary>
        /// <param name="code">待查找文本。</param>
        /// <returns>加号下标；不存在或出现多次时返回 NPos。</returns>
        [[nodiscard]] static SizeType SeparatorIndex(StringView code) noexcept
        {
            const SizeType first = code.IndexOf('+');
            if (first == StringView::NPos) { return StringView::NPos; }
            if (code.IndexOf('+', first + 1) != StringView::NPos) { return StringView::NPos; }
            return first;
        }
        /// <summary>判断是否为完整代码。</summary>
        /// <param name="code">待判断文本。</param>
        /// <returns>加号前恰好 8 位且加号后为 2 位时返回 true。</returns>
        [[nodiscard]] static bool IsFull(StringView code) noexcept
        {
            const SizeType separator = SeparatorIndex(code);
            if (separator != 8) { return false; }
            return code.Length() == 11;
        }
    private:
        /// <summary>判断字符是否属于 Plus Code 字符表。</summary>
        /// <param name="value">字符。</param>
        /// <returns>属于 2 至 9 或 C、F、G、H、J、M、P、Q、R、V、W、X 返回 true。</returns>
        static bool IsInAlphabet(char value) noexcept
        {
            const char* table = "23456789CFGHJMPQRVWX";
            for (SizeType index = 0; index < 20; ++index)
            {
                if (table[index] == value) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_OPENLOCATIONCODE_H
