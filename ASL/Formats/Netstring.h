// ============================================================================
//  ASL/Formats/Netstring.h
//  netstring 编码：<十进制长度>:<负载>,
//
//    * 长度是负载的字节数（不是字符数），因此二进制数据安全；
//    * 解码要求冒号、逗号齐全且长度与实际负载一致；
//    * DecodeAll 连续解码多个 netstring，任一非法则整体失败；
//    * 允许长度带前导零（如 05:hello,），拒绝空长度与超长负载。
// ============================================================================
#ifndef ASL_FORMATS_NETSTRING_H
#define ASL_FORMATS_NETSTRING_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>netstring 编解码器。</summary>
    class Netstring final
    {
    public:
        /// <summary>编码字节序列。</summary>
        /// <param name="data">数据指针（可为空，长度须为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出文本。</param>
        /// <returns>成功返回 true。</returns>
        static bool Encode(const void* data, SizeType length, String& output)
        {
            if (data == nullptr && length != 0) { return false; }
            String text;
            AppendUnsigned(text, length);
            text.PushBack(':');
            const Byte* bytes = static_cast<const Byte*>(data);
            for (SizeType index = 0; index < length; ++index)
            {
                text.PushBack(static_cast<char>(bytes[index]));
            }
            text.PushBack(',');
            output = std::move(text);
            return true;
        }

        /// <summary>编码字符串（按 UTF-8 字节数）。</summary>
        /// <param name="value">文本。</param>
        /// <returns>netstring 文本；参数非法时返回空串。</returns>
        static String Encode(StringView value)
        {
            String text;
            if (!Encode(value.Data(), value.Length(), text)) { return String(); }
            return text;
        }

        /// <summary>解码单个 netstring。</summary>
        /// <param name="text">输入文本（必须恰好是一个 netstring）。</param>
        /// <param name="output">负载字节；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Decode(StringView text, Collections::List<Byte>& output,
                           String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Byte> value;
            SizeType next = 0;
            if (!ReadOne(text, 0, value, next, error)) { return false; }
            if (next != text.Length())
            {
                SetError(error, "尾部存在多余数据");
                return false;
            }
            output = std::move(value);
            return true;
        }

        /// <summary>连续解码多个 netstring。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="items">输出负载列表；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool DecodeAll(StringView text, Collections::List<Collections::List<Byte>>& items,
                              String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Collections::List<Byte>> decoded;
            SizeType offset = 0;
            const SizeType textLength = text.Length();
            while (offset < textLength)
            {
                Collections::List<Byte> value;
                SizeType next = offset;
                if (!ReadOne(text, offset, value, next, error)) { return false; }
                decoded.PushBack(std::move(value));
                offset = next;
            }
            items = std::move(decoded);
            return true;
        }

        /// <summary>从指定偏移读取一个 netstring。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">输出负载。</param>
        /// <param name="next">输出下一个 netstring 的偏移。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadOne(StringView text, SizeType offset, Collections::List<Byte>& value,
                            SizeType& next, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (offset >= text.Length())
            {
                SetError(error, "没有可读取的内容");
                return false;
            }
            SizeType position = offset;
            SizeType length = 0;
            bool sawDigit = false;
            while (position < text.Length() && text.Data()[position] >= '0' &&
                   text.Data()[position] <= '9')
            {
                if (sawDigit && length > (static_cast<SizeType>(-1) - 9) / 10)
                {
                    SetError(error, "长度溢出");
                    return false;
                }
                length = length * 10 + static_cast<SizeType>(text.Data()[position] - '0');
                sawDigit = true;
                ++position;
                if (position - offset > 18)
                {
                    SetError(error, "长度数字过长");
                    return false;
                }
            }
            if (!sawDigit)
            {
                SetError(error, "缺少长度");
                return false;
            }
            if (position >= text.Length() || text.Data()[position] != ':')
            {
                SetError(error, "缺少冒号");
                return false;
            }
            ++position;
            if (length > text.Length() - position)
            {
                SetError(error, "负载长度越界");
                return false;
            }
            Collections::List<Byte> parsed;
            for (SizeType index = 0; index < length; ++index)
            {
                parsed.PushBack(static_cast<Byte>(text.Data()[position + index]));
            }
            position += length;
            if (position >= text.Length() || text.Data()[position] != ',')
            {
                SetError(error, "缺少逗号");
                return false;
            }
            ++position;
            value = std::move(parsed);
            next = position;
            return true;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>追加十进制无符号整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendUnsigned(String& text, SizeType value)
        {
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0 && length < 24);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_NETSTRING_H
