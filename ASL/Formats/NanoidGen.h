// ASL/Formats/NanoidGen.h
// NanoID 确定性短标识生成
#ifndef ASL_FORMATS_NANOIDGEN_H
#define ASL_FORMATS_NANOIDGEN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>NanoID 生成结果。</summary>
    struct NanoidGenInfo
    {
        /// <summary>生成的标识文本。</summary>
        String Text;
        /// <summary>实际写入的字符数。</summary>
        SizeType Length = 0;
        /// <summary>是否生成成功。</summary>
        bool IsValid = false;
    };

    /// <summary>NanoID 生成器。</summary>
    /// <remarks>
    /// 默认字符集 64 个字符（URL 安全），默认长度 21。
    /// 随机源是固定种子的线性同余发生器，输出完全确定，
    /// 便于测试与跨平台复现；真实场景请传入自己的种子。
    /// </remarks>
    class NanoidGen final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NanoidGen() = delete;

        /// <summary>默认长度。</summary>
        static constexpr SizeType DefaultLength = 21;
        /// <summary>字符集大小。</summary>
        static constexpr SizeType AlphabetSize = 64;
        /// <summary>默认种子。</summary>
        static constexpr UInt64 DefaultSeed = 0x2545F4914F6CDD1Dull;

        /// <summary>NanoID 默认字符集。</summary>
        /// <returns>64 个字符的常量字符串。</returns>
        static constexpr const char* Alphabet() noexcept
        {
            return "_-0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
        }

        /// <summary>把标识写入调用方缓冲（不含结尾 NUL）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <param name="length">需要的字符数。</param>
        /// <param name="seed">随机源种子。</param>
        /// <returns>写入的字符数；缓冲不足或参数非法返回 0。</returns>
        static SizeType Generate(char* output, SizeType capacity,
                                 SizeType length = DefaultLength,
                                 UInt64 seed = DefaultSeed) noexcept
        {
            if (output == nullptr || length == 0 || capacity < length) { return 0; }
            const char* alphabet = Alphabet();
            UInt64 state = seed == 0 ? DefaultSeed : seed;
            for (SizeType index = 0; index < length; ++index)
            {
                state = state * 6364136223846793005ull + 1442695040888963407ull;
                output[index] = alphabet[(state >> 33) % AlphabetSize];
            }
            return length;
        }

        /// <summary>校验文本是否只含默认字符集内的字符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>非空且字符全部合法返回 true。</returns>
        static bool IsValid(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const char* alphabet = Alphabet();
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                bool found = false;
                for (SizeType slot = 0; slot < AlphabetSize; ++slot)
                {
                    if (alphabet[slot] == ch)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_NANOIDGEN_H
