// ASL/Serialization/LengthPrefixedString.h
// 16 位长度前缀字符串编解码
#ifndef ASL_SERIALIZATION_LENGTHPREFIXEDSTRING_H
#define ASL_SERIALIZATION_LENGTHPREFIXEDSTRING_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>16 位长度前缀字符串编解码工具。</summary>
    class LengthPrefixedString final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LengthPrefixedString() = delete;
        /// <summary>写出 2 字节大端长度前缀 + 字符串内容的记录。</summary>
        /// <param name="value">字符串内容。</param>
        /// <param name="output">输出缓冲区（追加）。</param>
        /// <returns>写入字节数；内容超过 65535 字节返回 0。</returns>
        static SizeType Write(StringView value, String& output)
        {
            if (value.Length() > 65535) { return 0; }
            output.PushBack(static_cast<char>((value.Length() >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value.Length() & 0xFFu));
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i) { output.PushBack(value[i]); }
            return value.Length() + 2;
        }
        /// <summary>读取一条长度前缀字符串记录。</summary>
        /// <param name="data">输入字节视图。</param>
        /// <param name="value">输出字符串视图。</param>
        /// <returns>记录完整返回 true。</returns>
        [[nodiscard]] static bool TryRead(StringView data, StringView& value)
        {
            if (data.Length() < 2) { return false; }
            const SizeType len = (static_cast<SizeType>(static_cast<UInt8>(data[0])) << 8) |
                                 static_cast<SizeType>(static_cast<UInt8>(data[1]));
            if (data.Length() < len + 2) { return false; }
            value = data.SubView(2, len);
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_LENGTHPREFIXEDSTRING_H
