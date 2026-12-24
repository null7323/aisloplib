// ============================================================================
//  ASL/Data/MaskText.h
//  文本脱敏：保留首尾若干字符、中间以掩码字符替换
// ============================================================================
#ifndef ASL_DATA_MASKTEXT_H
#define ASL_DATA_MASKTEXT_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>文本掩码工具。</summary>
    class MaskText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MaskText() = delete;

        /// <summary>保留首尾字符，中间替换为掩码。</summary>
        /// <param name="input">原文。</param>
        /// <param name="keepStart">保留开头字符数。</param>
        /// <param name="keepEnd">保留结尾字符数。</param>
        /// <param name="mask">掩码字符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出长度（与输入等长）。</returns>
        static SizeType Mask(StringView input, SizeType keepStart, SizeType keepEnd,
                             char mask, String& output)
        {
            output.Clear();
            output.Reserve(input.Length());
            const SizeType length = input.Length();
            if (keepStart >= length || keepEnd >= length || keepStart + keepEnd >= length)
            {
                for (SizeType i = 0; i < length; ++i) { output.PushBack(input[i]); }
                return output.Length();
            }
            for (SizeType i = 0; i < keepStart; ++i) { output.PushBack(input[i]); }
            for (SizeType i = keepStart; i < length - keepEnd; ++i) { output.PushBack(mask); }
            for (SizeType i = length - keepEnd; i < length; ++i) { output.PushBack(input[i]); }
            return output.Length();
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_MASKTEXT_H
