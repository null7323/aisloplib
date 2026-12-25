// ASL/Serialization/CrcTableKernels.h
// 查表驱动 CRC 计算内核
#ifndef ASL_SERIALIZATION_CRCTABLEKERNELS_H
#define ASL_SERIALIZATION_CRCTABLEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>查表驱动 CRC 计算内核内核。</summary>
    class CrcTableKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CrcTableKernels() = delete;
        /// <summary>生成 256 项标准 CRC 查表。</summary>
        /// <param name="table">输出 256 项表。</param>
        /// <param name="polynomial">反射多项式。</param>
        /// <returns>无返回值。</returns>
        static void MakeTable(UInt32* table, UInt32 polynomial) noexcept
        {
            for (UInt32 i = 0; i < 256u; ++i)
            {
                UInt32 c = i;
                for (SizeType bit = 0; bit < 8; ++bit)
                {
                    c = ((c & 1u) != 0u) ? ((c >> 1) ^ polynomial) : (c >> 1);
                }
                table[i] = c;
            }
        }
        /// <summary>计算 CRC32 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="table">CRC 查表。</param>
        /// <returns>校验值。</returns>
        [[nodiscard]] static UInt32 Compute(const UInt8* data, SizeType length, const UInt32* table) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
            }
            return crc ^ 0xFFFFFFFFu;
        }
        /// <summary>以未取反的中间 CRC 状态继续累算。</summary>
        /// <param name="crc">中间状态。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="table">CRC 查表。</param>
        /// <returns>新中间状态。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 crc, const UInt8* data, SizeType length, const UInt32* table) noexcept
        {
            for (SizeType i = 0; i < length; ++i)
            {
                crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
            }
            return crc;
        }

        public:
        /// <summary>统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>空白个数。</returns>
        [[nodiscard]] static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(data[i]);
                if (c == 0x20u || (c - 0x09u) <= 0x04u) { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 十进制数字个数。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>数字个数。</returns>
        [[nodiscard]] static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (static_cast<unsigned char>(data[i] - '0') <= 9u) { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 小写字母个数。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>小写字母个数。</returns>
        [[nodiscard]] static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(data[i]);
                if (static_cast<unsigned char>(c - 'a') <= 25u) { ++total; }
            }
            return total;
        }

        /// <summary>判定字节序列是否全部为 ASCII（非 0x80 以上字节）。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>全部为 ASCII 返回 true。</returns>
        [[nodiscard]] static bool IsAllAscii(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return true; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                if (_mm_movemask_epi8(block) != 0) { return false; }
            }
            #endif
            for (; index < length; ++index)
            {
                if ((static_cast<unsigned char>(data[index]) & 0x80u) != 0) { return false; }
            }
            return true;
        }

        /// <summary>按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>词数。</returns>
        [[nodiscard]] static SizeType AsciiWordCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType count = 0;
            bool inWord = false;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(data[i]);
                const bool alnum = (c - '0') <= 9u || (static_cast<unsigned char>((c | 0x20u) - 'a') <= 25u);
                if (alnum && !inWord) { ++count; }
                inWord = alnum;
            }
            return count;
        }

    };
}
#endif  // ASL_SERIALIZATION_CRCTABLEKERNELS_H
