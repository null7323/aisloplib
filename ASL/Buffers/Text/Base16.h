#pragma once

// ============================================================================
//  ASL/Buffers/Text/Base16.h
//  Base16 / Hex 编解码（RFC 4648 §8）
//
//    * Encode(data, length, uppercase) —— 每字节两个十六进制字符
//    * TryDecode(text, output)         —— 大小写不敏感，拒绝奇数长度与非法字符
//
//  与其它编码的分工
//  --------------------------------------------------------------------------
//  Base16 每字节固定两个字符（体积 2 倍），没有任何压缩收益，但**可读性最好**：
//  调试输出、哈希摘要、协议常量、配置里的二进制小字段都用它。需要紧凑时
//  用 Base64/Base32，需要人工抄写用 Base58/Base32。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 编码默认大写；允许选择小写；
//  * 解码大小写都接受，输入长度必须是偶数，遇到非十六进制字符返回 false，
//    并且不向输出追加部分结果；
//  * 空输入编码为空串，解码空串得到空结果。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Buffers::Text
{
    /// <summary>Base16（十六进制）编解码。</summary>
    class Base16 final
    {
    public:
        /// <summary>构造 <c>Base16</c>：按参数初始化实例。</summary>
        Base16() = delete;

        /// <summary>编码为十六进制文本。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="uppercase">是否使用大写字母。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String Encode(const Byte* data, SizeType length,
                                           bool uppercase = true)
        {
            const char* digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
            String result;
            if (data == nullptr || length == 0) { return result; }
            result.Reserve(length * 2u);
            for (SizeType i = 0; i < length; ++i)
            {
                const Byte value = data[i];
                result.Append(digits[(value >> 4u) & 0x0Fu]);
                result.Append(digits[value & 0x0Fu]);
            }
            return result;
        }

        /// <summary>解码十六进制文本。</summary>
        /// <param name="text">文本（大小写不敏感）。</param>
        /// <param name="output">输出字节（失败时清空）。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryDecode(StringView text, Collections::List<Byte>& output)
        {
            output.Clear();
            if ((text.Length() % 2u) != 0u) { return false; }
            const SizeType count = text.Length() / 2u;
            output.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 high = DecodeDigit(text[i * 2u]);
                const Int32 low = DecodeDigit(text[i * 2u + 1u]);
                if (high < 0 || low < 0)
                {
                    output.Clear();
                    return false;
                }
                output.PushBack(static_cast<Byte>((high << 4) | low));
            }
            return true;
        }

    private:
        /// <summary>把一个十六进制字符还原成 4 位值。</summary>
        /// <param name="character">字符。</param>
        /// <returns>0..15；非法字符返回 -1。</returns>
        [[nodiscard]] static Int32 DecodeDigit(char character) noexcept
        {
            if (character >= '0' && character <= '9')
            {
                return static_cast<Int32>(character - '0');
            }
            if (character >= 'a' && character <= 'f')
            {
                return static_cast<Int32>(character - 'a') + 10;
            }
            if (character >= 'A' && character <= 'F')
            {
                return static_cast<Int32>(character - 'A') + 10;
            }
            return -1;
        }
    };
}
