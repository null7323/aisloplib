// ASL/Serialization/HexDecodeBytes.h
// 十六进制文本解码为字节
#ifndef ASL_SERIALIZATION_HEXDECODEBYTES_H
#define ASL_SERIALIZATION_HEXDECODEBYTES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>十六进制文本解码为字节工具。</summary>
    class HexDecodeBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexDecodeBytes() = delete;
        /// <summary>把偶数长度的十六进制文本解码为字节列表。</summary>
        /// <param name="text">十六进制文本，大小写均可。</param>
        /// <param name="output">输出字节列表（先清空；失败时清空）。</param>
        /// <returns>长度与字符合法返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<UInt8>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if ((text.Length() % 2u) != 0u) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; i += 2)
            {
                const int high = Nibble(text[i]);
                const int low = Nibble(text[i + 1]);
                if (high < 0 || low < 0)
                {
                    output.Clear();
                    return false;
                }
                output.PushBack(static_cast<UInt8>((high << 4) | low));
            }
            return true;
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}
#endif  // ASL_SERIALIZATION_HEXDECODEBYTES_H
