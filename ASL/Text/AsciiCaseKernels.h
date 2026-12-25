// ASL/Text/AsciiCaseKernels.h
// ASCII 大小写批量转换与忽略大小写匹配内核
#ifndef ASL_TEXT_ASCIICASEKERNELS_H
#define ASL_TEXT_ASCIICASEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 大小写批量转换与忽略大小写匹配内核工具。</summary>
    class AsciiCaseKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiCaseKernels() = delete;
        /// <summary>原地把 ASCII 字母转小写。</summary>
        /// <param name="data">字符缓冲区。</param>
        /// <param name="length">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType LowerInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 'A' && data[i] <= 'Z') { data[i] = static_cast<char>(data[i] - 'A' + 'a'); }
            }
            return length;
        }
        /// <summary>原地把 ASCII 字母转大写。</summary>
        /// <param name="data">字符缓冲区。</param>
        /// <param name="length">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType UpperInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 'a' && data[i] <= 'z') { data[i] = static_cast<char>(data[i] - 'a' + 'A'); }
            }
            return length;
        }
        /// <summary>忽略 ASCII 大小写比较两段文本。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                if (Lower(left[i]) != Lower(right[i])) { return false; }
            }
            return true;
        }
        /// <summary>忽略 ASCII 大小写判断前缀。</summary>
        /// <param name="text">文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType i = 0; i < prefixLength; ++i)
            {
                if (Lower(text[i]) != Lower(prefix[i])) { return false; }
            }
            return true;
        }
        /// <summary>忽略 ASCII 大小写查找子串。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="pattern">模式串。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindIgnoreCase(StringView text, StringView pattern) noexcept
        {
            if (pattern.IsEmpty()) { return 0; }
            if (pattern.Length() > text.Length()) { return InvalidIndex; }
            for (SizeType i = 0; i + pattern.Length() <= text.Length(); ++i)
            {
                SizeType k = 0;
                while (k < pattern.Length() && Lower(text[i + k]) == Lower(pattern[k])) { ++k; }
                if (k == pattern.Length()) { return i; }
            }
            return InvalidIndex;
        }
    private:
        /// <summary>ASCII 大写转小写。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }

        public:
        /// <summary>xorshift64* 伪随机步进（统计近似，非密码学安全）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>64 位伪随机数。</returns>
        static UInt64 Xorshift64(UInt64& state) noexcept
        {
            UInt64 x = state == 0 ? 0x9E3779B97F4A7C15ull : state;
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            state = x;
            return x * 0x2545F4914F6CDD1Dull;
        }

        /// <summary>PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>32 位伪随机数。</returns>
        static UInt32 Pcg32(UInt64& state) noexcept
        {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            const UInt32 rotated = static_cast<UInt32>(((state >> 18u) ^ state) >> 27u);
            const UInt32 shift = static_cast<UInt32>(state >> 59u);
            return (rotated >> shift) | (rotated << ((32u - shift) & 31u));
        }

        /// <summary>快速 32 位线性同余伪随机步进（低位均匀性较弱）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>32 位伪随机数。</returns>
        static UInt32 Lcg32(UInt32& state) noexcept
        {
            state = state * 1664525u + 1013904223u; return state;
        }

        /// <summary>把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <returns>近似均匀随机浮点数。</returns>
        static double ApproxUniform01(UInt64& state) noexcept
        {
            return static_cast<double>(Xorshift64(state) >> 11) * (1.0 / 9007199254740992.0);
        }

        /// <summary>取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。</summary>
        /// <param name="state">原地更新的状态。</param>
        /// <param name="bound">上界，须大于 0。</param>
        /// <returns>近似均匀的下标。</returns>
        static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
        {
            return bound == 0 ? 0u : static_cast<UInt32>(Xorshift64(state) % bound);
        }

    };
}
#endif  // ASL_TEXT_ASCIICASEKERNELS_H
