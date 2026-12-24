// ASL/Serialization/Utf16LeCodec.h
// UTF-16LE 编解码
#ifndef ASL_SERIALIZATION_UTF16LECODEC_H
#define ASL_SERIALIZATION_UTF16LECODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>UTF-16LE 编解码工具。</summary>
    class Utf16LeCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf16LeCodec() = delete;
        /// <summary>把 UTF-8 文本解码为 UTF-16 码元列表。</summary>
        /// <param name="utf8">UTF-8 文本。</param>
        /// <param name="units">输出码元列表（先清空）。</param>
        /// <returns>合法返回 true；失败清空。</returns>
        [[nodiscard]] static bool Encode(StringView utf8, Collections::List<UInt16>& units)
        {
            units.Clear();
            units.Reserve(utf8.Length());
            const char* data = utf8.Data();
            const SizeType length = utf8.Length();
            SizeType index = 0;
            while (index < length)
            {
                UInt32 codePoint = 0;
                if (!DecodeUtf8(data, length, index, codePoint))
                {
                    units.Clear();
                    return false;
                }
                if (codePoint <= 0xFFFFu) { units.PushBack(static_cast<UInt16>(codePoint)); }
                else
                {
                    const UInt32 value = codePoint - 0x10000u;
                    units.PushBack(static_cast<UInt16>(0xD800u + (value >> 10)));
                    units.PushBack(static_cast<UInt16>(0xDC00u + (value & 0x3FFu)));
                }
            }
            return true;
        }
        /// <summary>把 UTF-16 码元序列解码为 UTF-8 文本。</summary>
        /// <param name="units">UTF-16 码元。</param>
        /// <param name="count">码元数量。</param>
        /// <param name="utf8">输出字符串（先清空）。</param>
        /// <returns>合法返回 true；失败清空。</returns>
        [[nodiscard]] static bool Decode(const UInt16* units, SizeType count, String& utf8)
        {
            utf8.Clear();
            SizeType index = 0;
            while (index < count)
            {
                UInt32 codePoint = 0;
                const UInt16 first = units[index];
                if (first >= 0xD800u && first <= 0xDBFFu)
                {
                    if (index + 1 >= count || units[index + 1] < 0xDC00u || units[index + 1] > 0xDFFFu)
                    {
                        utf8.Clear();
                        return false;
                    }
                    codePoint = 0x10000u + ((static_cast<UInt32>(first) - 0xD800u) << 10) +
                                (static_cast<UInt32>(units[index + 1]) - 0xDC00u);
                    index += 2;
                }
                else if (first >= 0xDC00u && first <= 0xDFFFu)
                {
                    utf8.Clear();
                    return false;
                }
                else
                {
                    codePoint = first;
                    ++index;
                }
                AppendUtf8(codePoint, utf8);
            }
            return true;
        }
        /// <summary>把 UTF-8 文本编码为 UTF-16LE 字节流（不含 BOM）。</summary>
        /// <param name="utf8">UTF-8 文本。</param>
        /// <param name="output">输出字符串（先清空，内容为原始字节）。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool EncodeBytes(StringView utf8, String& output)
        {
            output.Clear();
            output.Reserve(utf8.Length());
            Collections::List<UInt16> units;
            if (!Encode(utf8, units)) { return false; }
            for (SizeType i = 0; i < units.Count(); ++i)
            {
                output.PushBack(static_cast<char>(units[i] & 0xFFu));
                output.PushBack(static_cast<char>((units[i] >> 8) & 0xFFu));
            }
            return true;
        }
        /// <summary>把 UTF-16LE 字节流解码为 UTF-8 文本。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="utf8">输出字符串（先清空）。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool DecodeBytes(const UInt8* data, SizeType length, String& utf8)
        {
            utf8.Clear();
            if ((length % 2u) != 0u || (length > 0 && data == nullptr)) { return false; }
            const SizeType count = length / 2;
            UInt16* units = count == 0 ? nullptr : new UInt16[count];
            for (SizeType i = 0; i < count; ++i)
            {
                units[i] = static_cast<UInt16>(data[i * 2] | (data[i * 2 + 1] << 8));
            }
            const bool ok = Decode(units, count, utf8);
            delete[] units;
            return ok;
        }
    private:
        /// <summary>严格解码一个 UTF-8 码点。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">输入输出下标。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool DecodeUtf8(const char* data, SizeType length,
                                               SizeType& index, UInt32& codePoint) noexcept
        {
            const UInt8 lead = static_cast<UInt8>(data[index]);
            SizeType extra = 0;
            UInt32 value = 0, minimum = 0;
            if (lead < 0x80u) { codePoint = lead; ++index; return true; }
            if ((lead & 0xE0u) == 0xC0u) { value = lead & 0x1Fu; extra = 1; minimum = 0x80u; }
            else if ((lead & 0xF0u) == 0xE0u) { value = lead & 0x0Fu; extra = 2; minimum = 0x800u; }
            else if ((lead & 0xF8u) == 0xF0u) { value = lead & 0x07u; extra = 3; minimum = 0x10000u; }
            else { return false; }
            if (index + extra >= length) { return false; }
            for (SizeType k = 1; k <= extra; ++k)
            {
                const UInt8 next = static_cast<UInt8>(data[index + k]);
                if ((next & 0xC0u) != 0x80u) { return false; }
                value = (value << 6) | (next & 0x3Fu);
            }
            if (value < minimum || value > 0x10FFFFu || (value >= 0xD800u && value <= 0xDFFFu))
            {
                return false;
            }
            codePoint = value;
            index += extra + 1;
            return true;
        }
        /// <summary>追加 UTF-8 编码码点。</summary>
        /// <param name="codePoint">码点。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUtf8(UInt32 codePoint, String& output)
        {
            if (codePoint < 0x80u) { output.PushBack(static_cast<char>(codePoint)); }
            else if (codePoint < 0x800u)
            {
                output.PushBack(static_cast<char>(0xC0u | (codePoint >> 6)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            else if (codePoint < 0x10000u)
            {
                output.PushBack(static_cast<char>(0xE0u | (codePoint >> 12)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            else
            {
                output.PushBack(static_cast<char>(0xF0u | (codePoint >> 18)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
        }
    };
}
#endif  // ASL_SERIALIZATION_UTF16LECODEC_H
