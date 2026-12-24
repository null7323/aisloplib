// ASL/Formats/CborDiagnostic.h
// CBOR 诊断记法（简化）
#ifndef ASL_FORMATS_CBORDIAGNOSTIC_H
#define ASL_FORMATS_CBORDIAGNOSTIC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CBOR 诊断记法输出器。</summary>
    /// <remarks>
    /// 只处理定长头：无符号/负整数、字节串、文本串、数组/映射起始；
    /// 输出形如 1、-2、h'0102'、"ab"、[3]、{2}，便于调试与日志。
    /// </remarks>
    class CborDiagnostic final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CborDiagnostic() = delete;
        /// <summary>把 CBOR 数据的首项转换为诊断文本。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="text">输出文本（先清空）。</param>
        /// <param name="consumed">输出消耗的字节数。</param>
        /// <returns>成功返回 true。</returns>
        static bool Describe(const Byte* data, SizeType count, String& text, SizeType& consumed)
        {
            text.Clear();
            text.Reserve(count);
            consumed = 0;
            if (data == nullptr || count == 0) { return false; }
            const Byte initial = data[0];
            const UInt8 major = static_cast<UInt8>(initial >> 5);
            const UInt8 additional = static_cast<UInt8>(initial & 0x1Fu);
            if (additional >= 28) { return false; }
            UInt64 argument = 0;
            SizeType headerSize = 1;
            if (additional < 24)
            {
                argument = additional;
            }
            else
            {
                const SizeType width = additional == 24 ? 1 : (additional == 25 ? 2
                    : (additional == 26 ? 4 : 8));
                if (1 + width > count) { return false; }
                for (SizeType index = 0; index < width; ++index)
                {
                    argument = (argument << 8) | data[1 + index];
                }
                headerSize = 1 + width;
            }
            switch (major)
            {
            case 0:
                AppendUnsigned(text, argument);
                consumed = headerSize;
                return true;
            case 1:
                text.PushBack('-');
                AppendUnsigned(text, argument + 1);
                consumed = headerSize;
                return true;
            case 2:
            {
                if (headerSize + argument > count) { return false; }
                text.Append(StringView("h'"));
                for (UInt64 index = 0; index < argument; ++index)
                {
                    AppendHexByte(text, data[headerSize + index]);
                }
                text.PushBack('\'');
                consumed = headerSize + static_cast<SizeType>(argument);
                return true;
            }
            case 3:
            {
                if (headerSize + argument > count) { return false; }
                text.PushBack('"');
                for (UInt64 index = 0; index < argument; ++index)
                {
                    text.PushBack(static_cast<char>(data[headerSize + index]));
                }
                text.PushBack('"');
                consumed = headerSize + static_cast<SizeType>(argument);
                return true;
            }
            case 4:
                text.PushBack('[');
                AppendUnsigned(text, argument);
                text.PushBack(']');
                consumed = headerSize;
                return true;
            case 5:
                text.PushBack('{');
                AppendUnsigned(text, argument);
                text.PushBack('}');
                consumed = headerSize;
                return true;
            default:
                return false;
            }
        }
    private:
        /// <summary>追加无符号十进制。</summary>
        /// <param name="text">输出文本。</param>
        /// <param name="value">值。</param>
        static void AppendUnsigned(String& text, UInt64 value)
        {
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value != 0);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }
        /// <summary>追加两位十六进制。</summary>
        /// <param name="text">输出文本。</param>
        /// <param name="value">字节。</param>
        static void AppendHexByte(String& text, Byte value)
        {
            static const char* kDigits = "0123456789abcdef";
            text.PushBack(kDigits[(value >> 4) & 0x0F]);
            text.PushBack(kDigits[value & 0x0F]);
        }
    };
}
#endif  // ASL_FORMATS_CBORDIAGNOSTIC_H
