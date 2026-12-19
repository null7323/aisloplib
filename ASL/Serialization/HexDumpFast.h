// ============================================================================
//  ASL/Serialization/HexDumpFast.h
//  十六进制转储快速路径：查表写字节 + 对齐 ASCII 柱 + 单次预留
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  调试日志、固件检查与协议抓包常以 hexdump 形式输出缓冲区。逐字节
//  用 snprintf 格式化需要解析格式串且调用开销高；本文件预置十六进制字符
//  表直接写字节，按 16 列（可配置宽度）输出偏移、两位十六进制与可打印
//  ASCII 柱，每 8 字节插入分组空格，缺失字节留空以保持列对齐。
// ============================================================================
#ifndef ASL_SERIALIZATION_HEXDUMPFAST_H
#define ASL_SERIALIZATION_HEXDUMPFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>缓冲区十六进制转储格式化工具。</summary>
    class HexDumpFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexDumpFast() = delete;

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

#endif  // ASL_SERIALIZATION_HEXDUMPFAST_H
