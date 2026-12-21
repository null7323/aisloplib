// ============================================================================
//  ASL/Runtime/GuidTextFast.h
//  GUID/UUID 文本解析与格式化：十六进制查表、可选连字符与花括号
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志关联、会话键与跨平台标识符常以 36 字符标准 GUID 或 32 字符紧凑
//  形式交换。逐字符字符判断与字符串拼接会产生临时对象；本文件用半字节
//  表一次把文本还原为 16 字节，并以固定布局写出大小写/连字符可选文本，
//  任何格式错误均不污染输出。
// ============================================================================
#ifndef ASL_RUNTIME_GUIDTEXTFAST_H
#define ASL_RUNTIME_GUIDTEXTFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Runtime
{
    /// <summary>16 字节 GUID 与文本互转工具。</summary>
    class GuidTextFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GuidTextFast() = delete;

        /// <summary>解析 GUID 文本为 16 字节。</summary>
        /// <param name="text">32 位十六进制文本，可带标准连字符与首尾花括号。</param>
        /// <param name="output">长度至少 16 的字节数组，失败不修改。</param>
        /// <returns>合法返回 true；长度、连字符或十六进制非法返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text,
                                          UInt8* output) noexcept
        {
            if (output == nullptr) { return false; }
            SizeType start = 0;
            SizeType end = text.Length();
            if (end >= 2 && text[0] == '{' && text[end - 1] == '}')
            {
                ++start;
                --end;
            }
            const SizeType hexLength = end - start;
            if (hexLength == 32)
            {
                return ParseDigits(text, start, end, false, output);
            }
            if (hexLength == 36)
            {
                return ParseDigits(text, start, end, true, output);
            }
            return false;
        }

        /// <summary>判断文本是否为合法 GUID。</summary>
        /// <param name="text">GUID 文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt8 bytes[16] = {};
            return Parse(text, bytes);
        }

        /// <summary>把 16 字节格式化为 GUID 文本。</summary>
        /// <param name="bytes">16 字节 GUID。</param>
        /// <param name="uppercase">是否输出大写十六进制。</param>
        /// <param name="withHyphens">是否按 8-4-4-4-12 插入连字符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数（36 或 32）；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Format(const UInt8* bytes,
                                               bool uppercase,
                                               bool withHyphens,
                                               String& output)
        {
            output.Clear();
            if (bytes == nullptr) { return 0; }
            const char* digits = uppercase
                               ? "0123456789ABCDEF" : "0123456789abcdef";
            output.Reserve(withHyphens ? 36 : 32);
            for (SizeType i = 0; i < 16; ++i)
            {
                if (withHyphens && (i == 4 || i == 6 || i == 8 || i == 10))
                {
                    output.PushBack('-');
                }
                output.PushBack(digits[bytes[i] >> 4]);
                output.PushBack(digits[bytes[i] & 0x0Fu]);
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        [[nodiscard]] static bool ParseDigits(StringView text, SizeType start,
                                                SizeType end, bool hyphens,
                                                UInt8* output) noexcept
        {
            UInt8 decoded[16] = {};
            SizeType digitIndex = 0;
            for (SizeType i = start; i < end; ++i)
            {
                const SizeType relative = i - start;
                if (hyphens && (relative == 8 || relative == 13 ||
                                relative == 18 || relative == 23))
                {
                    if (text[i] != '-') { return false; }
                    continue;
                }
                const int high = HexValue(text[i]);
                if (high < 0 || ++i >= end) { return false; }
                const int low = HexValue(text[i]);
                if (low < 0 || (digitIndex / 2) >= 16) { return false; }
                decoded[digitIndex / 2] =
                    static_cast<UInt8>((high << 4) | low);
                digitIndex += 2;
            }
            if (digitIndex != 32) { return false; }
            for (SizeType i = 0; i < 16; ++i) { output[i] = decoded[i]; }
            return true;
        }
    };
}  // namespace ASL::Runtime

#endif  // ASL_RUNTIME_GUIDTEXTFAST_H
