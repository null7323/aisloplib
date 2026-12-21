// ============================================================================
//  ASL/Net/ChunkedFrameFast.h
//  HTTP chunked 分块帧编解码：十六进制长度行、CRLF 校验与终止块
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP/1.1 chunked 传输把正文拆成"十六进制长度 + CRLF + 数据 + CRLF"，
//  错误解析会让后续帧全部错位。本文件在视图上单块解码，只在长度行、
//  数据区和尾随 CRLF 全部合法后追加输出并推进游标，失败不改调用方状态，
//  并支持扩展参数 ';' 跳过。
// ============================================================================
#ifndef ASL_NET_CHUNKEDFRAMEFAST_H
#define ASL_NET_CHUNKEDFRAMEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>HTTP chunked 单块帧编解码工具。</summary>
    class ChunkedFrameFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChunkedFrameFast() = delete;

        /// <summary>解析分块长度行（可含 ';' 扩展参数）。</summary>
        /// <param name="line">长度行（不含 CRLF）。</param>
        /// <param name="size">成功时写入块字节数。</param>
        /// <returns>合法十六进制且无溢出返回 true。</returns>
        [[nodiscard]] static bool HexSize(StringView line,
                                            SizeType& size) noexcept
        {
            SizeType pos = 0;
            SizeType value = 0;
            while (pos < line.Length())
            {
                const int digit = HexValue(line[pos]);
                if (digit < 0) { break; }
                if (value > (static_cast<SizeType>(-1) - 15) / 16)
                {
                    return false;
                }
                value = value * 16 + static_cast<SizeType>(digit);
                ++pos;
            }
            if (pos == 0) { return false; }
            if (pos < line.Length() && line[pos] != ';') { return false; }
            size = value;
            return true;
        }

        /// <summary>把一段数据编码为完整分块帧。</summary>
        /// <param name="data">块数据。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EncodeChunk(StringView data,
                                                    String& output)
        {
            output.Clear();
            char digits[20];
            SizeType count = 0;
            UInt64 value = static_cast<UInt64>(data.Length());
            static const char* hex = "0123456789abcdef";
            do
            {
                digits[count++] = hex[value & 0xFu];
                value >>= 4;
            } while (value != 0);
            output.Reserve(count + data.Length() + 4);
            for (SizeType i = count; i > 0; --i)
            {
                output.PushBack(digits[i - 1]);
            }
            output.PushBack('\r');
            output.PushBack('\n');
            for (SizeType i = 0; i < data.Length(); ++i)
            {
                output.PushBack(data[i]);
            }
            output.PushBack('\r');
            output.PushBack('\n');
            return output.Length();
        }

        /// <summary>写出零长度终止块。</summary>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>固定为 5（"0\r\n\r\n"）。</returns>
        [[nodiscard]] static SizeType EncodeFinal(String& output)
        {
            output.Clear();
            output.Reserve(5);
            output.PushBack('0');
            output.PushBack('\r');
            output.PushBack('\n');
            output.PushBack('\r');
            output.PushBack('\n');
            return 5;
        }

        /// <summary>从 offset 解码一个非空分块帧。</summary>
        /// <param name="input">字节流。</param>
        /// <param name="offset">读写偏移，成功时推进到下一帧起点。</param>
        /// <param name="output">成功时追加解码数据；失败保持不变。</param>
        /// <returns>成功返回 true；长度行、数据或尾随 CRLF 非法返回 false。</returns>
        [[nodiscard]] static bool DecodeChunk(StringView input,
                                                SizeType& offset,
                                                String& output)
        {
            if (offset >= input.Length()) { return false; }
            SizeType lineEnd = offset;
            while (lineEnd < input.Length() && input[lineEnd] != '\r' &&
                   input[lineEnd] != '\n')
            {
                ++lineEnd;
            }
            if (lineEnd >= input.Length() || input[lineEnd] != '\r' ||
                lineEnd + 1 >= input.Length() || input[lineEnd + 1] != '\n')
            {
                return false;
            }
            SizeType size = 0;
            if (!HexSize(input.SubView(offset, lineEnd - offset), size) ||
                size == 0)
            {
                return false;
            }
            const SizeType dataStart = lineEnd + 2;
            if (size > input.Length() - dataStart || size == 0)
            {
                return false;
            }
            const SizeType dataEnd = dataStart + size;
            if (dataEnd + 2 > input.Length() ||
                input[dataEnd] != '\r' || input[dataEnd + 1] != '\n')
            {
                return false;
            }
            String decoded;
            decoded.Reserve(size);
            for (SizeType i = dataStart; i < dataEnd; ++i)
            {
                decoded.PushBack(input[i]);
            }
            output.Reserve(output.Length() + size);
            for (SizeType i = 0; i < decoded.Length(); ++i)
            {
                output.PushBack(decoded[i]);
            }
            offset = dataEnd + 2;
            return true;
        }

        /// <summary>判断输入是否以零长度终止块开头。</summary>
        /// <param name="input">字节流。</param>
        /// <returns>以 "0\r\n" 开头返回 true。</returns>
        [[nodiscard]] static bool IsFinal(StringView input) noexcept
        {
            return input.Length() >= 3 && input[0] == '0' &&
                   input[1] == '\r' && input[2] == '\n';
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_CHUNKEDFRAMEFAST_H
