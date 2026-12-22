// ASL/Formats/UlidGen.h
// ULID：48 位时间戳 + 80 位随机数的 26 字符标识
#ifndef ASL_FORMATS_ULIDGEN_H
#define ASL_FORMATS_ULIDGEN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ULID 解析结果。</summary>
    struct UlidGenInfo
    {
        /// <summary>前 10 个字符还原出的毫秒时间戳。</summary>
        UInt64 Timestamp = 0;
        /// <summary>规范化后的 26 字符文本（大写）。</summary>
        String Text;
        /// <summary>是否解析成功。</summary>
        bool IsValid = false;
    };

    /// <summary>ULID 编码与解析。</summary>
    /// <remarks>
    /// 26 个 Crockford Base32 字符：前 10 个字符承载 48 位毫秒时间戳
    /// （首字符只有 3 位有效），后 16 个字符承载 80 位随机数。
    /// 字符表去掉了 I、L、O、U，解析时 I/L 归一为 1、O 归一为 0。
    /// </remarks>
    class UlidGen final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UlidGen() = delete;

        /// <summary>文本长度。</summary>
        static constexpr SizeType Length = 26;
        /// <summary>Crockford Base32 字符表。</summary>
        static constexpr const char* Crockford = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

        /// <summary>编码成 26 字符（不写结尾 NUL）。</summary>
        /// <param name="timestamp">毫秒时间戳（低 48 位有效）。</param>
        /// <param name="random">随机字节；为空时用时间戳派生确定序列。</param>
        /// <param name="randomLength">随机字节数。</param>
        /// <param name="output">输出缓冲，至少 26 字节。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>成功返回 true。</returns>
        static bool Encode(UInt64 timestamp, const Byte* random, SizeType randomLength,
                           char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity < Length) { return false; }
            Byte entropy[10] = {};
            if (random != nullptr && randomLength >= 10)
            {
                for (SizeType index = 0; index < 10; ++index) { entropy[index] = random[index]; }
            }
            else
            {
                UInt64 state = timestamp ^ 0x9E3779B97F4A7C15ull;
                for (SizeType index = 0; index < 10; ++index)
                {
                    state = state * 6364136223846793005ull + 1442695040888963407ull;
                    entropy[index] = static_cast<Byte>(state >> 40);
                }
            }
            for (SizeType index = 0; index < 10; ++index)
            {
                output[index] = Crockford[(timestamp >> (45 - index * 5)) & 0x1Full];
            }
            for (SizeType index = 0; index < 16; ++index)
            {
                const SizeType bit = index * 5;
                const SizeType byteIndex = bit / 8;
                const SizeType bitOffset = bit % 8;
                UInt16 window = entropy[byteIndex];
                window = static_cast<UInt16>(window << 8);
                if (byteIndex + 1 < 10) { window = static_cast<UInt16>(window | entropy[byteIndex + 1]); }
                output[10 + index] = Crockford[(window >> (11 - bitOffset)) & 0x1F];
            }
            return true;
        }

        /// <summary>解析 ULID 文本。</summary>
        /// <param name="text">26 字符文本。</param>
        /// <param name="info">输出结果。</param>
        /// <returns>长度与字符都合法返回 true。</returns>
        static bool Parse(StringView text, UlidGenInfo& info)
        {
            if (text.Length() != Length) { return false; }
            UInt64 timestamp = 0;
            for (SizeType index = 0; index < 10; ++index)
            {
                const UInt8 value = DecodeChar(text.Data()[index]);
                if (value > 31) { return false; }
                if (index == 0 && value > 7) { return false; }
                timestamp = (timestamp << 5) | value;
            }
            for (SizeType index = 10; index < Length; ++index)
            {
                if (DecodeChar(text.Data()[index]) > 31) { return false; }
            }
            UlidGenInfo result;
            result.Timestamp = timestamp;
            result.Text = String(text).ToUpperInvariant();
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>校验文本形态。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法 ULID 返回 true。</returns>
        static bool IsValid(StringView text)
        {
            UlidGenInfo info;
            return Parse(text, info);
        }

    private:
        /// <summary>字符转 5 位值（大小写不敏感）。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-31；非法返回 255。</returns>
        static UInt8 DecodeChar(char ch) noexcept
        {
            char upper = ch;
            if (upper >= 'a' && upper <= 'z') { upper = static_cast<char>(upper - 32); }
            for (SizeType index = 0; index < 32; ++index)
            {
                if (Crockford[index] == upper) { return static_cast<UInt8>(index); }
            }
            if (upper == 'I' || upper == 'L') { return 1; }
            if (upper == 'O') { return 0; }
            return 255;
        }
    };
}
#endif  // ASL_FORMATS_ULIDGEN_H
