#pragma once

// ============================================================================
//  ASL/Cryptography/Encoding.h
//  二进制 ↔ 文本的编码
//
//    * Hex      —— 十六进制（大小写可选）
//    * Base64   —— 标准字母表 + URL 安全变体（-_ 替代 +/，去掉填充）
//    * Base32   —— RFC 4648 字母表
//
//  所有编码均按“分块处理”实现，避免逐位的低效循环；
//  解码时对非法字符返回失败而不是静默丢弃。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    // ========================================================================
    //  Hex
    // ========================================================================
    /// <summary>类型 <c>Hex</c>：职责与用法见下列公开成员。</summary>
    class Hex final
    {
    public:
        /// <summary>返回小写双字符表（长度 512，每个字节占两项）。</summary>
        /// <returns>只读字符表指针。</returns>
        [[nodiscard]] static const char* LowerPairTable() noexcept
        {
            struct Table
            {
                char values[512];
                Table()
                {
                    const char* digits = "0123456789abcdef";
                    for (int i = 0; i < 256; ++i)
                    {
                        values[i * 2] = digits[(i >> 4) & 0xF];
                        values[i * 2 + 1] = digits[i & 0xF];
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>返回大写双字符表（长度 512）。</summary>
        /// <returns>只读字符表指针。</returns>
        [[nodiscard]] static const char* UpperPairTable() noexcept
        {
            struct Table
            {
                char values[512];
                Table()
                {
                    const char* digits = "0123456789ABCDEF";
                    for (int i = 0; i < 256; ++i)
                    {
                        values[i * 2] = digits[(i >> 4) & 0xF];
                        values[i * 2 + 1] = digits[i & 0xF];
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>返回 256 项半字节反查表（非法字符为 0xFF）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* NibbleTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0xFFu; }
                    for (int i = 0; i < 10; ++i) { values['0' + i] = static_cast<UInt8>(i); }
                    for (int i = 0; i < 6; ++i)
                    {
                        values['a' + i] = static_cast<UInt8>(10 + i);
                        values['A' + i] = static_cast<UInt8>(10 + i);
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>查询单个十六进制字符的半字节值。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0-15；非法字符返回 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            const UInt8 value = NibbleTable()[static_cast<unsigned char>(ch)];
            return value == 0xFFu ? -1 : static_cast<int>(value);
        }

        /// <summary>判断文本是否为严格偶数长度的十六进制串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>长度偶数且全部字符合法返回 true（空串返回 true）。</returns>
        [[nodiscard]] static bool IsHex(StringView text) noexcept
        {
            if ((text.Length() % 2) != 0) { return false; }
            const UInt8* table = NibbleTable();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] == 0xFFu) { return false; }
            }
            return true;
        }

        /// <summary>编码字节缓冲为十六进制字符串。</summary>
        /// <param name="data">字节指针；length 为 0 时可为空。</param>
        /// <param name="length">字节数。</param>
        /// <param name="upperCase">是否使用大写字母。</param>
        /// <returns>十六进制文本；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length, bool upperCase = false)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            if (length == 0 || bytes == nullptr) { return String(); }
            const char* table = upperCase ? UpperPairTable() : LowerPairTable();
            return String::Build(length * 2, [bytes, length, table](char* destination)
            {
                SizeType out = 0;
                for (SizeType i = 0; i < length; ++i)
                {
                    const unsigned char value = static_cast<unsigned char>(bytes[i]);
                    destination[out++] = table[value * 2];
                    destination[out++] = table[value * 2 + 1];
                }
            });
        }

        /// <summary>编码字节列表为十六进制字符串。</summary>
        /// <param name="data">字节列表。</param>
        /// <param name="upperCase">是否使用大写字母。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String Encode(const Collections::List<Byte>& data, bool upperCase = false)
        {
            return Encode(data.Data(), data.Count(), upperCase);
        }

        /// <summary>把字节串追加编码为十六进制文本。</summary>
        /// <param name="bytes">原始字节视图。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="upper">true 使用大写字母，false 使用小写。</param>
        static void AppendEncode(StringView bytes, String& output, bool upper = false)
        {
            if (bytes.IsEmpty()) { return; }
            output.Reserve(output.Length() + bytes.Length() * 2);
            const char* table = upper ? UpperPairTable() : LowerPairTable();
            const SizeType bytesLength = bytes.Length();
            for (SizeType i = 0; i < bytesLength; ++i)
            {
                const unsigned char value = static_cast<unsigned char>(bytes[i]);
                output.PushBack(table[value * 2]);
                output.PushBack(table[value * 2 + 1]);
            }
        }

        /// <summary>把字节串编码为十六进制字符串。</summary>
        /// <param name="bytes">原始字节视图。</param>
        /// <param name="upper">是否使用大写字母。</param>
        /// <returns>十六进制文本；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(StringView bytes, bool upper = false)
        {
            String output;
            AppendEncode(bytes, output, upper);
            return output;
        }

        /// <summary>严格解码十六进制文本为字节串。</summary>
        /// <param name="hex">十六进制文本；allowWhitespace 为 true 时忽略 ASCII 空白。</param>
        /// <param name="output">追加目标；失败时保持不变。</param>
        /// <param name="allowWhitespace">是否跳过空格/制表/换行。</param>
        /// <returns>全部合法且高半字节齐全返回 true。</returns>
        static bool TryDecode(StringView hex, String& output, bool allowWhitespace = false)
        {
            const UInt8* table = NibbleTable();
            String decoded;
            SizeType pos = 0;
            SizeType digits = 0;
            UInt8 high = 0;
            const SizeType hexLength = hex.Length();
            while (pos < hexLength)
            {
                const char ch = hex[pos++];
                const UInt8 value = table[static_cast<unsigned char>(ch)];
                if (value == 0xFFu)
                {
                    if (allowWhitespace && (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'))
                    {
                        continue;
                    }
                    return false;
                }
                if ((digits & 1u) == 0)
                {
                    high = value;
                }
                else
                {
                    decoded.PushBack(static_cast<char>((high << 4) | value));
                }
                ++digits;
            }
            if ((digits & 1u) != 0) { return false; }
            output.Append(StringView(decoded));
            return true;
        }

        /// <summary>解码为独立字节串；失败返回空串。</summary>
        /// <param name="hex">十六进制文本。</param>
        /// <param name="allowWhitespace">是否忽略 ASCII 空白。</param>
        /// <returns>解码字节；非法输入返回空串。</returns>
        [[nodiscard]] static String DecodeOrEmpty(StringView hex,
                                                  bool allowWhitespace = false)
        {
            String output;
            return TryDecode(hex, output, allowWhitespace) ? output : String();
        }

        /// <summary>解码十六进制文本为字节列表；奇数长度或非法字符返回 false。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">文本长度。</param>
        /// <param name="output">输出列表（先清空）。</param>
        /// <returns>全部字符合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const char* text, SizeType length, Collections::List<Byte>& output)
        {
            if ((length % 2) != 0) { return false; }
            output.Clear();
            output.Reserve(length / 2);
            for (SizeType i = 0; i < length; i += 2)
            {
                const int high = ValueOf(text[i]);
                const int low = ValueOf(text[i + 1]);
                if (high < 0 || low < 0) { return false; }
                output.PushBack(static_cast<Byte>((high << 4) | low));
            }
            return true;
        }

        /// <summary>解码十六进制文本为字节列表。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">文本长度。</param>
        /// <returns>解码结果；失败时为空列表。</returns>
        [[nodiscard]] static Collections::List<Byte> Decode(const char* text, SizeType length)
        {
            Collections::List<Byte> result;
            (void)Decode(text, length, result);
            return result;
        }

    private:
        /// <summary>字符对应的半字节值；非法返回 -1。</summary>
        /// <param name="c">输入字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int ValueOf(char c)
        {
            return Nibble(c);
        }
    };

    // ========================================================================
    //  Base64
    // ========================================================================
    /// <summary>类型 <c>Base64</c>：职责与用法见下列公开成员。</summary>
    class Base64 final
    {
    public:
        /// <summary>编码为 Base64 文本；urlSafe 使用 -_ 字母表并省略填充。</summary>
        /// <param name="data">字节指针；length 非零时不可为空。</param>
        /// <param name="length">字节数。</param>
        /// <param name="urlSafe">是否使用 URL 安全字母表且不写 '=' 填充。</param>
        /// <returns>编码结果；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length, bool urlSafe = false)
        {
            const char* table = urlSafe ? UrlAlphabet() : StandardAlphabet();
            const Byte* bytes = static_cast<const Byte*>(data);
            if (length == 0 || bytes == nullptr)
            {
                return String();
            }

            const SizeType fullTriples = length / 3;
            const SizeType remaining = length - fullTriples * 3;
            SizeType outLength = fullTriples * 4;
            if (remaining != 0)
            {
                outLength += remaining == 1 ? (urlSafe ? 2 : 4) : (urlSafe ? 3 : 4);
            }

            return String::Build(outLength, [bytes, length, fullTriples, remaining, urlSafe, table](
                                                 char* destination)
            {
                SizeType out = 0;
                for (SizeType i = 0; i < fullTriples; ++i)
                {
                    const Byte* group = bytes + i * 3;
                    const UInt32 triple = (static_cast<UInt32>(group[0]) << 16) |
                                          (static_cast<UInt32>(group[1]) << 8) |
                                          static_cast<UInt32>(group[2]);
                    destination[out++] = table[(triple >> 18) & 0x3F];
                    destination[out++] = table[(triple >> 12) & 0x3F];
                    destination[out++] = table[(triple >> 6) & 0x3F];
                    destination[out++] = table[triple & 0x3F];
                }

                if (remaining == 1)
                {
                    const UInt32 triple = static_cast<UInt32>(bytes[length - 1]) << 16;
                    destination[out++] = table[(triple >> 18) & 0x3F];
                    destination[out++] = table[(triple >> 12) & 0x3F];
                    if (!urlSafe)
                    {
                        destination[out++] = '=';
                        destination[out++] = '=';
                    }
                }
                else if (remaining == 2)
                {
                    const UInt32 triple = (static_cast<UInt32>(bytes[length - 2]) << 16) |
                                          (static_cast<UInt32>(bytes[length - 1]) << 8);
                    destination[out++] = table[(triple >> 18) & 0x3F];
                    destination[out++] = table[(triple >> 12) & 0x3F];
                    destination[out++] = table[(triple >> 6) & 0x3F];
                    if (!urlSafe)
                    {
                        destination[out++] = '=';
                    }
                }
            });
        }

        /// <summary>编码字节列表为 Base64 文本。</summary>
        /// <param name="data">字节列表。</param>
        /// <param name="urlSafe">是否使用 URL 安全字母表。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String Encode(const Collections::List<Byte>& data, bool urlSafe = false)
        {
            return Encode(data.Data(), data.Count(), urlSafe);
        }

        /// <summary>解码 Base64 文本（同时接受标准与 URL 安全字母表）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">文本长度。</param>
        /// <param name="output">输出列表；失败时被清空。</param>
        /// <returns>全部字符合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const char* text, SizeType length, Collections::List<Byte>& output)
        {
            output.Clear();
            if (length == 0) { return true; }
            if (text == nullptr) { return false; }
            output.Reserve((length / 4) * 3 + 3);
            const UInt8* table = DecodeTable();
            UInt32 accumulator = 0;
            int bitsCollected = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(text[i]);
                if (c == '=' || c == '\n' || c == '\r' || c == ' ' || c == '\t')
                {
                    continue;
                }
                const UInt8 value = table[c];
                if (value == 0xFF)
                {
                    output.Clear();
                    return false;
                }
                accumulator = (accumulator << 6) | static_cast<UInt32>(value);
                bitsCollected += 6;
                if (bitsCollected >= 8)
                {
                    bitsCollected -= 8;
                    output.PushBack(static_cast<Byte>((accumulator >> bitsCollected) & 0xFF));
                }
            }
            return true;
        }

        /// <summary>解码 Base64 文本并返回字节列表。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">文本长度。</param>
        /// <returns>解码结果；失败时为空列表。</returns>
        [[nodiscard]] static Collections::List<Byte> Decode(const char* text, SizeType length)
        {
            Collections::List<Byte> result;
            (void)Decode(text, length, result);
            return result;
        }

        /// <summary>解码 Base64 文本视图（同时接受两种字母表）。</summary>
        /// <param name="text">输入文本视图。</param>
        /// <param name="output">输出列表；失败时被清空。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<Byte>& output)
        {
            return Decode(text.Data(), text.Length(), output);
        }

        /// <summary>解码 Base64 文本视图并返回字节列表。</summary>
        /// <param name="text">输入文本视图。</param>
        /// <returns>解码结果；失败时为空列表。</returns>
        [[nodiscard]] static Collections::List<Byte> Decode(StringView text)
        {
            Collections::List<Byte> result;
            (void)Decode(text.Data(), text.Length(), result);
            return result;
        }

        /// <summary>标准 Base64 字母表。</summary>
        /// <returns>64 字符表指针。</returns>
        [[nodiscard]] static const char* StandardAlphabet() noexcept
        {
            return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        }

        /// <summary>URL 安全 Base64 字母表。</summary>
        /// <returns>64 字符表指针。</returns>
        [[nodiscard]] static const char* UrlAlphabet() noexcept
        {
            return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        }

        /// <summary>解码查表（0-63 为有效值，0xFF 为非法）。</summary>
        /// <returns>256 项表指针。</returns>
        [[nodiscard]] static const UInt8* DecodeTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int index = 0; index < 256; ++index) { values[index] = 0xFF; }
                    const char* standard = StandardAlphabet();
                    for (int index = 0; index < 64; ++index)
                    {
                        values[static_cast<unsigned char>(standard[index])] =
                            static_cast<UInt8>(index);
                    }
                    values[static_cast<unsigned char>('-')] = 62;
                    values[static_cast<unsigned char>('_')] = 63;
                }
            };
            static const Table table;
            return table.values;
        }

    private:
        /// <summary>字符对应的 6 位值；非法返回 -1。</summary>
        /// <param name="c">待判定字符。</param>
        /// <returns>0-63 或 -1。</returns>
        [[nodiscard]] static int ValueOf(char c)
        {
            const UInt8 value = DecodeTable()[static_cast<unsigned char>(c)];
            return value == 0xFF ? -1 : static_cast<int>(value);
        }
    };

    // ========================================================================
    //  Base32（RFC 4648）
    // ========================================================================
    /// <summary>类型 <c>Base32</c>：职责与用法见下列公开成员。</summary>
    class Base32
    {
    public:
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="withPadding">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length, bool withPadding = true)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            if (length == 0 || bytes == nullptr)
            {
                return String();
            }

            const SizeType fullGroups = length / 5;
            const SizeType remaining = length - fullGroups * 5;
            SizeType totalLength = fullGroups * 8;
            if (remaining != 0)
            {
                const SizeType characters = (remaining == 1) ? 2
                                      : (remaining == 2) ? 4
                                      : (remaining == 3) ? 5 : 7;
                totalLength += withPadding ? 8 : characters;
            }

            // 输出长度可预先算出：单次分配直写，省掉 List 中转与二次拷贝。
            return String::Build(totalLength, [bytes, fullGroups, remaining, withPadding](
                                                 char* destination)
            {
                static const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
                SizeType out = 0;
                for (SizeType i = 0; i < fullGroups; ++i)
                {
                    UInt64 group = 0;
                    for (int j = 0; j < 5; ++j)
                    {
                        group = (group << 8) | bytes[i * 5 + static_cast<SizeType>(j)];
                    }
                    for (int j = 7; j >= 0; --j)
                    {
                        destination[out++] = alphabet[static_cast<SizeType>((group >> (j * 5)) & 0x1F)];
                    }
                }

                if (remaining != 0)
                {
                    UInt64 group = 0;
                    for (SizeType j = 0; j < remaining; ++j)
                    {
                        group = (group << 8) | bytes[fullGroups * 5 + j];
                    }
                    group <<= (5 - remaining) * 8;

                    const SizeType characters = (remaining == 1) ? 2
                                          : (remaining == 2) ? 4
                                          : (remaining == 3) ? 5 : 7;
                    for (SizeType j = 7; j + 1 > 8 - characters; --j)
                    {
                        destination[out++] = alphabet[static_cast<SizeType>((group >> (j * 5)) & 0x1F)];
                    }
                    if (withPadding)
                    {
                        for (SizeType j = 0; j < 8 - characters; ++j)
                        {
                            destination[out++] = '=';
                        }
                    }
                }
            });
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const char* text, SizeType length, Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(length);
            UInt64 accumulator = 0;
            int bitsCollected = 0;

            for (SizeType i = 0; i < length; ++i)
            {
                char c = text[i];
                if (c == '=' || c == '\n' || c == '\r' || c == ' ')
                {
                    continue;
                }
                int value;
                if (c >= 'A' && c <= 'Z') { value = c - 'A'; }
                else if (c >= '2' && c <= '7') { value = c - '2' + 26; }
                else if (c >= 'a' && c <= 'z') { value = c - 'a'; }
                else { return false; }

                accumulator = (accumulator << 5) | static_cast<UInt64>(value);
                bitsCollected += 5;
                if (bitsCollected >= 8)
                {
                    bitsCollected -= 8;
                    output.PushBack(static_cast<Byte>((accumulator >> bitsCollected) & 0xFF));
                }
            }
            return true;
        }
    };

}  // namespace ASL::Cryptography
