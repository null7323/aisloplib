#pragma once

// ============================================================================
//  ASL/Serialization/Serialization.h
//  序列化模块汇总头
//
//    * Json.h            —— JSON 值模型、解析器、写出器
//    * JsonSerializer.h  —— 反射 <-> JSON 的桥（ToJson / FromJson / ToJsonText）
//    * Json/JsonNode.h   —— 可变 DOM（JsonNode / JsonObject / JsonArray / JsonPrimitive）
//    * Utf8JsonWriter.h  —— 流式写出（不建 DOM；可写内存也可写 Stream）
//    * Utf8JsonReader.h  —— 流式读取（token 级、零拷贝、严格校验）
//    * JsonSchema.h      —— JSON Schema 校验（Draft 2020-12 常用子集，
//                           含 $ref / 组合关键字 / 完整错误路径）
// ============================================================================

#include "Json.h"
#include "JsonConverter.h"
#include "JsonDocument.h"
#include "JsonSchema.h"
#include "JsonSerializer.h"
#include "Json/JsonNode.h"
#include "Json/JsonCanonical.h"
#include "Utf8JsonWriter.h"
#include "Utf8JsonReader.h"
#include "Protobuf.h"
#include "JsonPatch.h"

// ---- 合并自 Serialization/BinaryRecord.h ----
// ============================================================================
//  ASL/Serialization/BinaryRecord.h
//  长度前缀记录帧：UInt32 小端帧长与 UInt16 小端字段读取
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  二进制 RPC、日志块与自定义容器常用 [UInt32 长度][负载] 帧结构，负载
//  内再用 [UInt16 长度][字段] 表达字段。逐字节拼长度容易出错；本文件
//  集中实现小端长度读写、边界检查与完整帧跳过，任何错误都不改游标。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>长度前缀二进制记录与字段解析工具。</summary>
    class BinaryRecord final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinaryRecord() = delete;

        /// <summary>写出一条 [UInt32 长度][负载] 记录。</summary>
        /// <param name="payload">负载视图。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数（4 + 负载长度）。</returns>
        [[nodiscard]] static SizeType BuildFrame(StringView payload,
                                                   String& output)
        {
            output.Clear();
            const UInt32 size = static_cast<UInt32>(payload.Length());
            output.Reserve(4 + payload.Length());
            output.PushBack(static_cast<char>(size & 0xFFu));
            output.PushBack(static_cast<char>((size >> 8) & 0xFFu));
            output.PushBack(static_cast<char>((size >> 16) & 0xFFu));
            output.PushBack(static_cast<char>((size >> 24) & 0xFFu));
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                output.PushBack(payload[i]);
            }
            return output.Length();
        }

        /// <summary>跳过当前完整记录帧。</summary>
        /// <param name="data">字节流。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="offset">读写偏移，成功时推进到下一帧。</param>
        /// <param name="payloadLength">成功时写入负载长度。</param>
        /// <returns>头部与负载均完整返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool SkipRecord(const UInt8* data, SizeType length,
                                               SizeType& offset,
                                               SizeType& payloadLength) noexcept
        {
            if (data == nullptr || length - offset < 4 || offset > length)
            {
                return false;
            }
            const UInt32 size = ReadUInt32(data + offset);
            const SizeType remaining = length - offset - 4;
            if (static_cast<SizeType>(size) > remaining) { return false; }
            payloadLength = static_cast<SizeType>(size);
            offset += 4 + payloadLength;
            return true;
        }

        /// <summary>统计从开头连续可解析的完整帧数。</summary>
        /// <param name="data">字节流。</param>
        /// <param name="length">可用字节数。</param>
        /// <returns>完整帧数量。</returns>
        [[nodiscard]] static SizeType CountRecords(const UInt8* data,
                                                     SizeType length) noexcept
        {
            SizeType offset = 0;
            SizeType payloadLength = 0;
            SizeType count = 0;
            while (SkipRecord(data, length, offset, payloadLength)) { ++count; }
            return count;
        }

        /// <summary>从记录负载中读取一个 UInt16 长度前缀字段。</summary>
        /// <param name="payload">负载字节。</param>
        /// <param name="payloadLength">负载长度。</param>
        /// <param name="offset">读写偏移，成功时推进到下一字段。</param>
        /// <param name="field">成功时写入字段视图。</param>
        /// <returns>头部与字段完整返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool ReadField(const UInt8* payload,
                                              SizeType payloadLength,
                                              SizeType& offset,
                                              StringView& field) noexcept
        {
            if (payload == nullptr || offset > payloadLength ||
                payloadLength - offset < 2)
            {
                return false;
            }
            const UInt32 size = static_cast<UInt32>(payload[offset]) |
                                (static_cast<UInt32>(payload[offset + 1]) << 8);
            const SizeType remaining = payloadLength - offset - 2;
            if (static_cast<SizeType>(size) > remaining) { return false; }
            field = StringView(reinterpret_cast<const char*>(payload + offset + 2),
                               static_cast<SizeType>(size));
            offset += 2 + static_cast<SizeType>(size);
            return true;
        }

    private:
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* p) noexcept
        {
            return static_cast<UInt32>(p[0]) |
                   (static_cast<UInt32>(p[1]) << 8) |
                   (static_cast<UInt32>(p[2]) << 16) |
                   (static_cast<UInt32>(p[3]) << 24);
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/HexDumpOps.h ----
// ============================================================================
//  ASL/Serialization/HexDumpOps.h
//  十六进制转储快速路径：查表写字节 + 对齐 ASCII 柱 + 单次预留
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  调试日志、固件检查与协议抓包常以 hexdump 形式输出缓冲区。逐字节
//  用 snprintf 格式化需要解析格式串且调用开销高；本文件预置十六进制字符
//  表直接写字节，按 16 列（可配置宽度）输出偏移、两位十六进制与可打印
//  ASCII 柱，每 8 字节插入分组空格，缺失字节留空以保持列对齐。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>缓冲区十六进制转储格式化工具。</summary>
    class HexDumpOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexDumpOps() = delete;

        /// <summary>把字节缓冲格式化为多行十六进制转储文本。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="width">每行字节数，有效范围 1..32；0 按 16 处理。</param>
        /// <param name="baseOffset">首行偏移地址（按 8 位十六进制输出）。</param>
        /// <returns>转储文本；空输入返回空串。</returns>
        [[nodiscard]] static String Format(StringView data, SizeType width = 16,
                                            UInt32 baseOffset = 0)
        {
            String output;
            AppendFormatted(data, output, width, baseOffset);
            return output;
        }

        /// <summary>把转储文本追加到目标字符串。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="width">每行字节数，0 按 16 处理。</param>
        /// <param name="baseOffset">首行偏移。</param>
        static void AppendFormatted(StringView data, String& output,
                                     SizeType width = 16, UInt32 baseOffset = 0)
        {
            if (data.IsEmpty()) { return; }
            if (width == 0 || width > 32) { width = 16; }
            static const char digits[] = "0123456789abcdef";
            const SizeType length = data.Length();
            output.Reserve(output.Length() + ((length + width - 1) / width) *
                                                (12 + width * 4 + 3));
            for (SizeType start = 0; start < length; start += width)
            {
                const UInt32 address = baseOffset + static_cast<UInt32>(start);
                for (int shift = 28; shift >= 0; shift -= 4)
                {
                    output.PushBack(digits[(address >> shift) & 0xFu]);
                }
                output.Append(StringView("  "));
                for (SizeType i = 0; i < width; ++i)
                {
                    if (start + i < length)
                    {
                        const unsigned char value =
                            static_cast<unsigned char>(data[start + i]);
                        output.PushBack(digits[value >> 4]);
                        output.PushBack(digits[value & 0xFu]);
                        output.PushBack(' ');
                    }
                    else
                    {
                        output.Append(StringView("   "));
                    }
                    if ((i + 1) % 8 == 0)
                    {
                        output.PushBack(' ');
                    }
                }
                output.PushBack('|');
                for (SizeType i = 0; i < width && start + i < length; ++i)
                {
                    const unsigned char value =
                        static_cast<unsigned char>(data[start + i]);
                    output.PushBack((value >= 0x20u && value <= 0x7Eu)
                                        ? static_cast<char>(value) : '.');
                }
                output.PushBack('|');
                output.PushBack('\n');
            }
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/JsonNumber.h ----
// ============================================================================
//  ASL/Serialization/JsonNumber.h
//  JSON 数字严格解析与整数快速格式化：无区域设置依赖 + 单遍文法校验
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  JSON 只接受 [-?][0|[1-9][0-9]*](.[0-9]+)?([eE][+-]?[0-9]+)? 形式，
//  而系统 strtod 会接受前导空白、+ 号、inf/nan 且受 locale 小数点影响。
//  本文件手工校验 JSON 文法并累加尾数/指数，拒绝所有非规范形式；整数
//  写出直接逆序取位到栈缓冲，避免 snprintf 格式解析与分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>JSON 数字解析与整数格式化快速路径。</summary>
    class JsonNumber final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonNumber() = delete;

        /// <summary>按 JSON 数字文法解析为 double。</summary>
        /// <param name="text">候选数字文本（整串必须完全匹配）。</param>
        /// <param name="value">成功时写入结果；失败保持不变。</param>
        /// <returns>文法合法且未上溢返回 true；非法、空白、前导零或上溢返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text, double& value) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0) { return false; }
            SizeType pos = 0;
            bool negative = false;
            if (text[pos] == '-')
            {
                negative = true;
                ++pos;
            }
            if (pos >= length) { return false; }
            double mantissa = 0.0;
            SizeType significant = 0;
            if (text[pos] == '0')
            {
                ++pos;
                if (pos < length && text[pos] >= '0' && text[pos] <= '9') { return false; }
            }
            else if (text[pos] >= '1' && text[pos] <= '9')
            {
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (significant < 19)
                    {
                        mantissa = mantissa * 10.0 + static_cast<double>(text[pos] - '0');
                        ++significant;
                        if (mantissa != 0.0) { /* 计数仅用于尾数截断 */ }
                    }
                    ++pos;
                }
            }
            else
            {
                return false;
            }
            int fractionDigits = 0;
            if (pos < length && text[pos] == '.')
            {
                ++pos;
                if (pos >= length || text[pos] < '0' || text[pos] > '9') { return false; }
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (significant < 19)
                    {
                        mantissa = mantissa * 10.0 + static_cast<double>(text[pos] - '0');
                        ++significant;
                    }
                    ++fractionDigits;
                    ++pos;
                }
            }
            int exponent = 0;
            if (pos < length && (text[pos] == 'e' || text[pos] == 'E'))
            {
                ++pos;
                bool expNegative = false;
                if (pos < length && (text[pos] == '+' || text[pos] == '-'))
                {
                    expNegative = text[pos] == '-';
                    ++pos;
                }
                if (pos >= length || text[pos] < '0' || text[pos] > '9') { return false; }
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (exponent < 10000)
                    {
                        exponent = exponent * 10 + (text[pos] - '0');
                    }
                    ++pos;
                }
                if (expNegative) { exponent = -exponent; }
            }
            if (pos != length) { return false; }
            int totalExponent = exponent - fractionDigits;
            if (totalExponent > 308) { return false; }
            double result = mantissa;
            if (totalExponent > 0)
            {
                while (totalExponent > 0)
                {
                    const int step = totalExponent > 22 ? 22 : totalExponent;
                    result *= PowersOfTen()[step];
                    totalExponent -= step;
                }
                if (result > 1.7976931348623157e308) { return false; }
            }
            else if (totalExponent < 0)
            {
                while (totalExponent < 0)
                {
                    const int step = totalExponent < -22 ? 22 : -totalExponent;
                    result /= PowersOfTen()[step];
                    totalExponent += step;
                }
            }
            value = negative ? -result : result;
            return true;
        }

        /// <summary>按 JSON 整数文法解析为 64 位有符号整数（不接受小数点与指数）。</summary>
        /// <param name="text">候选整数文本。</param>
        /// <param name="value">成功时写入结果；失败保持不变。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(StringView text, Int64& value) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0) { return false; }
            SizeType pos = 0;
            const bool negative = text[0] == '-';
            if (negative) { ++pos; }
            if (pos >= length) { return false; }
            if (text[pos] == '0')
            {
                ++pos;
                if (pos != length) { return false; }
                value = 0;
                return true;
            }
            if (text[pos] < '1' || text[pos] > '9') { return false; }
            const UInt64 limit = negative ? (static_cast<UInt64>(1) << 63)
                                          : ((static_cast<UInt64>(1) << 63) - 1ull);
            UInt64 result = 0;
            while (pos < length)
            {
                const char ch = text[pos];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (result > (limit - digit) / 10ull) { return false; }
                result = result * 10ull + digit;
                ++pos;
            }
            value = negative
                        ? (result == (static_cast<UInt64>(1) << 63)
                               ? static_cast<Int64>(-9223372036854775807LL - 1)
                               : -static_cast<Int64>(result))
                        : static_cast<Int64>(result);
            return true;
        }

        /// <summary>把十进制整数追加到目标字符串（无区域设置、无格式化开销）。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="output">追加目标。</param>
        static void AppendInt64(Int64 value, String& output)
        {
            UInt64 magnitude = 0;
            if (value < 0)
            {
                output.PushBack('-');
                magnitude = static_cast<UInt64>(-(value + 1)) + 1ull;
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            char reversed[20];
            SizeType count = 0;
            if (magnitude == 0)
            {
                reversed[count++] = '0';
            }
            else
            {
                while (magnitude != 0)
                {
                    reversed[count++] = static_cast<char>('0' + (magnitude % 10));
                    magnitude /= 10;
                }
            }
            output.Reserve(output.Length() + count);
            while (count > 0) { output.PushBack(reversed[--count]); }
        }

        /// <summary>格式化为独立十进制字符串。</summary>
        /// <param name="value">有符号整数。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] static String FormatInt64(Int64 value)
        {
            String output;
            AppendInt64(value, output);
            return output;
        }

    private:
        static const double* PowersOfTen() noexcept
        {
            static const double table[23] = {
                1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
                1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
            };
            return table;
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/JsonPointerOps.h ----
// ============================================================================
//  ASL/Serialization/JsonPointerOps.h
//  RFC 6901 JSON Pointer 词法工具：转义/还原、合法性、路径分段与数组下标
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置补丁、JSON Patch 与调试路径常用 /a/b~1c 指向子值，其中 ~1 表示
//  '/'、~0 表示 '~'。每次按 '/' 盲目拆分会把转义斜杠误当分隔符；本文件
//  提供令牌转义与严格还原、整体合法性校验、按原始段提取以及符合 RFC
//  的无前导零数组下标解析，全部对视图操作无需构造中间路径。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>JSON Pointer 转义、分段与数组下标解析工具。</summary>
    class JsonPointerOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonPointerOps() = delete;

        /// <summary>把单个引用令牌转义为 JSON Pointer 片段。</summary>
        /// <param name="token">原始键名。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>转义后长度。</returns>
        [[nodiscard]] static SizeType EscapeToken(StringView token, String& output)
        {
            output.Clear();
            output.Reserve(token.Length());
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                const char ch = token[i];
                if (ch == '~') { output.PushBack('~'); output.PushBack('0'); }
                else if (ch == '/') { output.PushBack('~'); output.PushBack('1'); }
                else { output.PushBack(ch); }
            }
            return output.Length();
        }

        /// <summary>还原 JSON Pointer 令牌中的 ~0 与 ~1 转义。</summary>
        /// <param name="token">已转义令牌。</param>
        /// <param name="output">输出字符串，先清空后写入；非法输入保持不变。</param>
        /// <returns>成功返回 true；~ 后不是 0 或 1 返回 false。</returns>
        [[nodiscard]] static bool UnescapeToken(StringView token, String& output)
        {
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                if (token[i] == '~')
                {
                    if (i + 1 >= token.Length() ||
                        (token[i + 1] != '0' && token[i + 1] != '1'))
                    {
                        return false;
                    }
                    ++i;
                }
            }
            output.Clear();
            output.Reserve(token.Length());
            for (SizeType i = 0; i < token.Length(); ++i)
            {
                if (token[i] == '~')
                {
                    output.PushBack(token[i + 1] == '0' ? '~' : '/');
                    ++i;
                }
                else
                {
                    output.PushBack(token[i]);
                }
            }
            return true;
        }

        /// <summary>校验整条 JSON Pointer 的语法。</summary>
        /// <param name="pointer">指针文本；空串表示整个文档。</param>
        /// <returns>空串或以 / 开头且转义合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView pointer) noexcept
        {
            if (pointer.IsEmpty()) { return true; }
            if (pointer[0] != '/') { return false; }
            for (SizeType i = 1; i < pointer.Length(); ++i)
            {
                if (pointer[i] == '~')
                {
                    if (i + 1 >= pointer.Length() ||
                        (pointer[i + 1] != '0' && pointer[i + 1] != '1'))
                    {
                        return false;
                    }
                    ++i;
                }
            }
            return true;
        }

        /// <summary>统计 JSON Pointer 中的令牌个数。</summary>
        /// <param name="pointer">指针文本。</param>
        /// <returns>令牌个数；空指针返回 0，非法指针也返回 0。</returns>
        [[nodiscard]] static SizeType CountTokens(StringView pointer) noexcept
        {
            if (pointer.IsEmpty() || !IsValid(pointer)) { return 0; }
            SizeType count = 0;
            const SizeType pointerLength = pointer.Length();
            for (SizeType i = 0; i < pointerLength; ++i)
            {
                if (pointer[i] == '/') { ++count; }
            }
            return count;
        }

        /// <summary>按序号提取指针中的原始（未反转义）令牌视图。</summary>
        /// <param name="pointer">指针文本。</param>
        /// <param name="index">令牌序号，从 0 开始。</param>
        /// <param name="rawToken">成功时写入原始令牌视图。</param>
        /// <returns>存在该令牌返回 true；空指针或越界返回 false。</returns>
        [[nodiscard]] static bool GetToken(StringView pointer, SizeType index,
                                             StringView& rawToken) noexcept
        {
            if (pointer.IsEmpty() || !IsValid(pointer)) { return false; }
            SizeType current = 0;
            SizeType start = 1;
            for (SizeType i = 1; i <= pointer.Length(); ++i)
            {
                if (i == pointer.Length() || pointer[i] == '/')
                {
                    if (current == index)
                    {
                        rawToken = pointer.SubView(start, i - start);
                        return true;
                    }
                    ++current;
                    start = i + 1;
                }
            }
            return false;
        }

        /// <summary>把数组令牌解析为非负下标（禁止前导零）。</summary>
        /// <param name="rawToken">未反转义的令牌，如 "0" 或 "12"。</param>
        /// <param name="index">成功时写入下标。</param>
        /// <returns>合法返回 true；空串、负号、前导零、非数字或溢出返回 false。</returns>
        [[nodiscard]] static bool ArrayIndex(StringView rawToken,
                                               SizeType& index) noexcept
        {
            const SizeType length = rawToken.Length();
            if (length == 0) { return false; }
            if (rawToken[0] < '0' || rawToken[0] > '9') { return false; }
            if (length > 1 && rawToken[0] == '0') { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = rawToken[i];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull)
                {
                    return false;
                }
                value = value * 10ull + digit;
                if (value > static_cast<UInt64>(static_cast<SizeType>(-1)))
                {
                    return false;
                }
            }
            index = static_cast<SizeType>(value);
            return true;
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/JsonValidate.h ----
// ============================================================================
//  ASL/Serialization/JsonValidate.h
//  RFC 8259 JSON 严格校验：无分配递归下降 + 嵌套深度上限 + 数字/转义语法
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  不可信网络输入在构造 JSON DOM 前应先确认语法合法，否则解析器可能
//  在错误路径上分配大量临时节点。本文件直接在字符串视图上按文法校验
//  对象、数组、字符串、数字、true/false/null，拒绝前导零、尾逗号、控制
//  字符与非法转义，并限制嵌套深度避免栈溢出，通过后才继续后续解析。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>严格 JSON 语法校验工具。</summary>
    class JsonValidate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonValidate() = delete;

        /// <summary>校验文本是否为完整合法的 JSON 值（允许首尾空白）。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>合法返回 true；空文本或存在尾随内容返回 false。</returns>
        [[nodiscard]] static bool Validate(StringView text) noexcept
        {
            SizeType pos = 0;
            SkipWhitespace(text, pos);
            if (!ParseValue(text, pos, 0)) { return false; }
            SkipWhitespace(text, pos);
            return pos == text.Length();
        }

        /// <summary>校验文本是否为单个合法 JSON 数字（不含首尾空白）。</summary>
        /// <param name="text">数字文本。</param>
        /// <returns>符合 JSON number 文法返回 true。</returns>
        [[nodiscard]] static bool ValidateNumber(StringView text) noexcept
        {
            SizeType pos = 0;
            if (!ParseNumber(text, pos)) { return false; }
            return pos == text.Length();
        }

    private:
        [[nodiscard]] static bool IsWhitespace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
        }

        static void SkipWhitespace(StringView text, SizeType& pos) noexcept
        {
            while (pos < text.Length() && IsWhitespace(text[pos])) { ++pos; }
        }

        [[nodiscard]] static bool IsDigit(char ch) noexcept
        {
            return ch >= '0' && ch <= '9';
        }

        [[nodiscard]] static bool IsHex(char ch) noexcept
        {
            return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
                   (ch >= 'A' && ch <= 'F');
        }

        [[nodiscard]] static bool MatchLiteral(StringView text, SizeType& pos,
                                                 const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (pos + i >= text.Length() || text[pos + i] != literal[i])
                {
                    return false;
                }
                ++i;
            }
            pos += i;
            return true;
        }

        [[nodiscard]] static bool ParseNumber(StringView text,
                                                SizeType& pos) noexcept
        {
            const SizeType length = text.Length();
            if (pos >= length) { return false; }
            if (text[pos] == '-') { ++pos; }
            if (pos >= length) { return false; }
            if (text[pos] == '0')
            {
                ++pos;
            }
            else if (text[pos] >= '1' && text[pos] <= '9')
            {
                while (pos < length && IsDigit(text[pos])) { ++pos; }
            }
            else
            {
                return false;
            }
            if (pos < length && text[pos] == '.')
            {
                ++pos;
                if (pos >= length || !IsDigit(text[pos])) { return false; }
                while (pos < length && IsDigit(text[pos])) { ++pos; }
            }
            if (pos < length && (text[pos] == 'e' || text[pos] == 'E'))
            {
                ++pos;
                if (pos < length && (text[pos] == '+' || text[pos] == '-'))
                {
                    ++pos;
                }
                if (pos >= length || !IsDigit(text[pos])) { return false; }
                while (pos < length && IsDigit(text[pos])) { ++pos; }
            }
            return true;
        }

        [[nodiscard]] static bool ParseString(StringView text,
                                                SizeType& pos) noexcept
        {
            const SizeType length = text.Length();
            if (pos >= length || text[pos] != '"') { return false; }
            ++pos;
            while (pos < length)
            {
                const char ch = text[pos++];
                if (ch == '"') { return true; }
                if (static_cast<unsigned char>(ch) < 0x20u) { return false; }
                if (ch != '\\') { continue; }
                if (pos >= length) { return false; }
                const char escape = text[pos++];
                if (escape == '"' || escape == '\\' || escape == '/' ||
                    escape == 'b' || escape == 'f' || escape == 'n' ||
                    escape == 'r' || escape == 't')
                {
                    continue;
                }
                if (escape != 'u' || pos + 4 > length) { return false; }
                for (SizeType i = 0; i < 4; ++i)
                {
                    if (!IsHex(text[pos + i])) { return false; }
                }
                pos += 4;
            }
            return false;
        }

        [[nodiscard]] static bool ParseValue(StringView text, SizeType& pos,
                                               SizeType depth) noexcept
        {
            if (depth > 128) { return false; }
            SkipWhitespace(text, pos);
            if (pos >= text.Length()) { return false; }
            const char ch = text[pos];
            if (ch == '{') { return ParseObject(text, pos, depth); }
            if (ch == '[') { return ParseArray(text, pos, depth); }
            if (ch == '"') { return ParseString(text, pos); }
            if (ch == 't') { return MatchLiteral(text, pos, "true"); }
            if (ch == 'f') { return MatchLiteral(text, pos, "false"); }
            if (ch == 'n') { return MatchLiteral(text, pos, "null"); }
            if (ch == '-' || IsDigit(ch)) { return ParseNumber(text, pos); }
            return false;
        }

        [[nodiscard]] static bool ParseArray(StringView text, SizeType& pos,
                                               SizeType depth) noexcept
        {
            ++pos;
            SkipWhitespace(text, pos);
            if (pos < text.Length() && text[pos] == ']')
            {
                ++pos;
                return true;
            }
            while (true)
            {
                SkipWhitespace(text, pos);
                if (!ParseValue(text, pos, depth + 1)) { return false; }
                SkipWhitespace(text, pos);
                if (pos >= text.Length()) { return false; }
                if (text[pos] == ',')
                {
                    ++pos;
                    continue;
                }
                if (text[pos] == ']')
                {
                    ++pos;
                    return true;
                }
                return false;
            }
        }

        [[nodiscard]] static bool ParseObject(StringView text, SizeType& pos,
                                                SizeType depth) noexcept
        {
            ++pos;
            SkipWhitespace(text, pos);
            if (pos < text.Length() && text[pos] == '}')
            {
                ++pos;
                return true;
            }
            while (true)
            {
                SkipWhitespace(text, pos);
                if (!ParseString(text, pos)) { return false; }
                SkipWhitespace(text, pos);
                if (pos >= text.Length() || text[pos] != ':') { return false; }
                ++pos;
                SkipWhitespace(text, pos);
                if (!ParseValue(text, pos, depth + 1)) { return false; }
                SkipWhitespace(text, pos);
                if (pos >= text.Length()) { return false; }
                if (text[pos] == ',')
                {
                    ++pos;
                    continue;
                }
                if (text[pos] == '}')
                {
                    ++pos;
                    return true;
                }
                return false;
            }
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/Leb128Ops.h ----
// ============================================================================
//  ASL/Serialization/Leb128Ops.h
//  LEB128 变长整数编解码：无符号/有符号 SLEB128，最多 10 字节且防溢出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  DWARF 调试信息、WebAssembly 指令流与 Protobuf 风格编码使用 7 位一组
//  的变长整数表示小值。本文件提供无符号与有符号 LEB128 的精确长度、编码
//  与解码：编码前检查容量避免半写，解码到局部变量并在截断、超过 10 字节
//  或末字节载荷越界时返回 false，成功后才写回输出参数。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Serialization
{
    /// <summary>LEB128 变长整数编码与解码工具。</summary>
    class Leb128Ops final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Leb128Ops() = delete;

        /// <summary>计算无符号 LEB128 编码字节数。</summary>
        /// <param name="value">无符号值。</param>
        /// <returns>1..10 字节。</returns>
        [[nodiscard]] static SizeType EncodedLengthUInt(UInt64 value) noexcept
        {
            SizeType length = 0;
            do
            {
                ++length;
                value >>= 7;
            } while (value != 0);
            return length;
        }

        /// <summary>计算有符号 LEB128 编码字节数。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>1..10 字节。</returns>
        [[nodiscard]] static SizeType EncodedLengthInt(Int64 value) noexcept
        {
            SizeType length = 0;
            while (true)
            {
                ++length;
                const UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                const bool done = (value == 0 && (byte & 0x40) == 0) ||
                                  (value == -1 && (byte & 0x40) != 0);
                if (done) { break; }
            }
            return length;
        }

        /// <summary>把无符号整数编码为 LEB128。</summary>
        /// <param name="value">待编码值。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <returns>写入字节数；空指针或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType EncodeUInt(UInt64 value, UInt8* output,
                                                   SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            if (EncodedLengthUInt(value) > capacity) { return 0; }
            SizeType written = 0;
            while (true)
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                if (value != 0) { byte |= 0x80u; }
                output[written++] = byte;
                if (value == 0) { break; }
            }
            return written;
        }

        /// <summary>解码无符号 LEB128。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="value">成功时写入解码值。</param>
        /// <param name="consumed">成功时写入消耗字节数。</param>
        /// <returns>成功返回 true；截断或溢出返回 false 且不改输出。</returns>
        [[nodiscard]] static bool DecodeUInt(const UInt8* data, SizeType length,
                                               UInt64& value,
                                               SizeType& consumed) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            UInt64 result = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                if (i == 9)
                {
                    if ((byte & 0xFEu) != 0) { return false; }
                    result |= static_cast<UInt64>(byte & 0x01u) << 63;
                    value = result;
                    consumed = 10;
                    return true;
                }
                result |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0)
                {
                    value = result;
                    consumed = i + 1;
                    return true;
                }
                shift += 7;
            }
            return false;
        }

        /// <summary>把有符号整数编码为 SLEB128。</summary>
        /// <param name="value">待编码值。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <returns>写入字节数；空指针或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType EncodeInt(Int64 value, UInt8* output,
                                                  SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            if (EncodedLengthInt(value) > capacity) { return 0; }
            SizeType written = 0;
            while (true)
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                const bool done = (value == 0 && (byte & 0x40) == 0) ||
                                  (value == -1 && (byte & 0x40) != 0);
                if (!done) { byte |= 0x80u; }
                output[written++] = byte;
                if (done) { break; }
            }
            return written;
        }

        /// <summary>解码有符号 SLEB128。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="value">成功时写入解码值。</param>
        /// <param name="consumed">成功时写入消耗字节数。</param>
        /// <returns>成功返回 true；截断或格式非法返回 false 且不改输出。</returns>
        [[nodiscard]] static bool DecodeInt(const UInt8* data, SizeType length,
                                              Int64& value,
                                              SizeType& consumed) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            UInt64 result = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                const UInt32 payload = static_cast<UInt32>(byte & 0x7Fu);
                if (i == 9)
                {
                    if ((byte & 0x80u) != 0) { return false; }
                    if (payload != 0x00u && payload != 0x7Fu) { return false; }
                    if (payload == 0x7Fu) { result |= (1ull << 63); }
                    value = static_cast<Int64>(result);
                    consumed = 10;
                    return true;
                }
                result |= static_cast<UInt64>(payload) << shift;
                if ((byte & 0x80u) == 0)
                {
                    if ((byte & 0x40u) != 0 && shift + 7 < 64)
                    {
                        result |= (~0ull << (shift + 7));
                    }
                    value = static_cast<Int64>(result);
                    consumed = i + 1;
                    return true;
                }
                shift += 7;
            }
            return false;
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/Varint.h ----
// ============================================================================
//  ASL/Serialization/Varint.h
//  LEB128 / Protobuf varint 快速编解码：精确长度、连续写与严格溢出校验
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  协议字段、索引表与稀疏编码大量使用 varint。通用 List<Byte> 写出会逐字节
//  检查容器容量；本文件直接写入预分配 String 字节缓冲，编码长度一次算出，
//  解码采用展开的 7 位装载循环并在第 10 字节严格校验溢出，失败不改输出。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "WirePerfKernels.h"

namespace ASL::Serialization
{
    /// <summary>无符号 LEB128（proto2/proto3 varint）快速路径。</summary>
    class Varint final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Varint() = delete;

        /// <summary>计算无符号整数的 varint 字节数。</summary>
        /// <param name="value">64 位无符号值。</param>
        /// <returns>字节数，范围 1..10。</returns>
        [[nodiscard]] static SizeType EncodedLength(UInt64 value) noexcept
        {
            SizeType length = 1;
            while (value >= 0x80u) { value >>= 7; ++length; }
            return length;
        }

        /// <summary>把 varint 追加到字节字符串（精确预留一次）。</summary>
        /// <param name="value">待编码值。</param>
        /// <param name="output">字节输出（可已有前缀）。</param>
        /// <returns>追加的字节数。</returns>
        static SizeType Append(UInt64 value, String& output)
        {
            const SizeType length = EncodedLength(value);
            output.Reserve(output.Length() + length);
            const SizeType start = output.Length();
            while (value >= 0x80u)
            {
                output.PushBack(static_cast<char>((value & 0x7Fu) | 0x80u));
                value >>= 7;
            }
            output.PushBack(static_cast<char>(value));
            return output.Length() - start;
        }

        /// <summary>编码为独立字节串。</summary>
        /// <param name="value">待编码值。</param>
        /// <returns>varint 字节串。</returns>
        [[nodiscard]] static String Encode(UInt64 value)
        {
            String output;
            (void)Append(value, output);
            return output;
        }

        /// <summary>从偏移处解码一个 varint，并报告消费的字节数。</summary>
        /// <param name="input">字节输入。</param>
        /// <param name="offset">起始偏移；成功时推进到下一个字节。</param>
        /// <param name="output">成功时写入解码值，失败保持不变。</param>
        /// <returns>成功返回 true；截断、超过 10 字节或第 10 字节溢出返回 false。</returns>
        [[nodiscard]] static bool TryDecode(StringView input, SizeType& offset,
                                            UInt64& output) noexcept
        {
            UInt64 result = 0;
            SizeType pos = offset;
            for (int shift = 0; shift <= 63; shift += 7)
            {
                if (pos >= input.Length()) { return false; }
                const UInt64 byte = static_cast<UInt8>(input[pos++]);
                const UInt64 payload = byte & 0x7Fu;
                if (shift == 63)
                {
                    if (payload > 1u || (byte & 0x80u) != 0u) { return false; }
                    result |= payload << 63;
                    offset = pos;
                    output = result;
                    return true;
                }
                result |= payload << shift;
                if ((byte & 0x80u) == 0u)
                {
                    offset = pos;
                    output = result;
                    return true;
                }
            }
            return false;
        }

        /// <summary>要求整个输入恰好是一个合法 varint。</summary>
        /// <param name="input">字节输入。</param>
        /// <param name="output">成功时写入解码值，失败保持不变。</param>
        /// <returns>整串合法返回 true。</returns>
        [[nodiscard]] static bool TryDecodeAll(StringView input,
                                               UInt64& output) noexcept
        {
            SizeType offset = 0;
            UInt64 parsed = 0;
            if (!TryDecode(input, offset, parsed)) { return false; }
            if (offset != input.Length()) { return false; }
            output = parsed;
            return true;
        }

        /// <summary>ZigZag 有符号编码（将小负数映射为小无符号数）。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>无符号 ZigZag 值。</returns>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1) ^
                   static_cast<UInt64>(value >> 63);
        }

        /// <summary>ZigZag 解码。</summary>
        /// <param name="value">无符号 ZigZag 值。</param>
        /// <returns>原始有符号值。</returns>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (~(value & 1ull) + 1ull));
        }
    };
}  // namespace ASL::Serialization

// ---- 合并自 Serialization/HexParseFast.h（已移除 Fast 后缀）----
namespace ASL::Serialization
{
    /// <summary>十六进制文本解析。</summary>
    /// <remarks>
    /// 半字节用区间比较直接换算（数字 / 大写 / 小写三段），不需要 256 项表；
    /// 解析前先校验长度与字符集，失败时不写输出。
    /// </remarks>
    class HexParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexParse() = delete;
        /// <summary>单个十六进制字符转半字节。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15；非法返回 -1。</returns>
        [[nodiscard]] static Int32 Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
        /// <summary>判断是否全为十六进制字符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法返回 true（空串视为合法）。</returns>
        [[nodiscard]] static bool IsHex(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (Nibble(text.Data()[i]) < 0) { return false; }
            }
            return true;
        }
        /// <summary>解析为字节数组。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量（字节）。</param>
        /// <returns>写入字节数；奇数长度或容量不足返回 0。</returns>
        static SizeType Parse(StringView text, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr || text.Length() % 2 != 0) { return 0; }
            const SizeType bytes = text.Length() / 2;
            if (bytes > capacity) { return 0; }
            for (SizeType i = 0; i < bytes; ++i)
            {
                const Int32 high = Nibble(text.Data()[i * 2]);
                const Int32 low = Nibble(text.Data()[i * 2 + 1]);
                if (high < 0 || low < 0) { return 0; }
                output[i] = static_cast<Byte>((high << 4) | low);
            }
            return bytes;
        }
        /// <summary>解析 32 位无符号整数。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseUInt32(StringView text, UInt32& value) noexcept
        {
            value = 0;
            if (text.Length() == 0 || text.Length() > 8) { return false; }
            UInt32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const Int32 nibble = Nibble(text.Data()[i]);
                if (nibble < 0) { return false; }
                result = (result << 4) | static_cast<UInt32>(nibble);
            }
            value = result;
            return true;
        }
    };
}

// ---- 合并自 Serialization/VarintZigZagFast.h（已移除 Fast 后缀）----
namespace ASL::Serialization
{
    /// <summary>有符号整数的 zigzag + LEB128 编解码。</summary>
    /// <remarks>
    /// zigzag 把小的负数映射到小的无符号数（-1→1、1→2），
    /// 之后接 LEB128 即可让"接近零"的有符号值只占一个字节。
    /// </remarks>
    class VarintZigZag final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintZigZag() = delete;
        /// <summary>zigzag 编码。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>无符号编码。</returns>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1)
                ^ static_cast<UInt64>(value >> 63);
        }
        /// <summary>zigzag 解码。</summary>
        /// <param name="value">无符号编码。</param>
        /// <returns>有符号值。</returns>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (~(value & 1ull) + 1ull));
        }
        /// <summary>编码有符号值到缓冲。</summary>
        /// <param name="value">有符号值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType Write(Int64 value, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            UInt64 encoded = ZigZagEncode(value);
            SizeType written = 0;
            do
            {
                if (written >= capacity) { return 0; }
                Byte byte = static_cast<Byte>(encoded & 0x7Fu);
                encoded >>= 7;
                if (encoded != 0) { byte = static_cast<Byte>(byte | 0x80u); }
                output[written++] = byte;
            } while (encoded != 0);
            return written;
        }
        /// <summary>从缓冲解码有符号值。</summary>
        /// <param name="input">输入缓冲。</param>
        /// <param name="count">可用字节数。</param>
        /// <param name="value">输出有符号值。</param>
        /// <returns>消耗字节数；非法返回 0。</returns>
        static SizeType Read(const Byte* input, SizeType count, Int64& value) noexcept
        {
            value = 0;
            if (input == nullptr) { return 0; }
            UInt64 encoded = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < count && i < 10; ++i)
            {
                const Byte byte = input[i];
                encoded |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                shift += 7;
                if ((byte & 0x80u) == 0)
                {
                    value = ZigZagDecode(encoded);
                    return i + 1;
                }
            }
            return 0;
        }
        /// <summary>编码后的字节数。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>1-10。</returns>
        [[nodiscard]] static SizeType SizeOf(Int64 value) noexcept
        {
            UInt64 encoded = ZigZagEncode(value);
            SizeType size = 1;
            while (encoded >= 0x80u)
            {
                encoded >>= 7;
                ++size;
            }
            return size;
        }
    };
}
