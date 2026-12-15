#pragma once

// ============================================================================
//  ASL/Diagnostics/HexDump.h
//  HexDump —— 经典 hexdump 文本格式（偏移 + 十六进制 + ASCII 三列）
//
//    格式（每行 bytesPerLine 字节，默认 16）：
//        00000000  48 65 6C 6C 6F 20 57 6F  72 6C 64  |Hello World|
//
//    * 可打印 ASCII（0x20..0x7E）按原样输出，其余为 '.'
//    * 尾部不满一行的 hex 列仍按完整宽度占位（对齐 ASCII 列）
//    * 空输入返回空串
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Diagnostics
{
    /// <summary>hexdump 文本生成器。</summary>
    class HexDump final
    {
    public:
        /// <summary>每行默认字节数。</summary>
        static constexpr SizeType DefaultBytesPerLine = 16;

        /// <summary>禁用实例化，格式化都是静态函数。</summary>
        HexDump() = delete;

        /// <summary>生成 hexdump 文本。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="baseAddress">首行显示的偏移基数。</param>
        /// <param name="bytesPerLine">每行字节数（≥1）。</param>
        /// <returns>多行文本（含换行）。</returns>
        [[nodiscard]] static String Dump(const void* data, SizeType length,
                                         UInt32 baseAddress = 0,
                                         SizeType bytesPerLine = DefaultBytesPerLine)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            const SizeType safePerLine = (bytesPerLine < 1) ? 1 : bytesPerLine;
            String result;
            for (SizeType offset = 0; offset < length || (offset == 0 && length == 0);
                 offset += safePerLine)
            {
                AppendAddress(result, baseAddress + static_cast<UInt32>(offset));
                result.Append("  ");
                // 十六进制列（固定宽度，不足补空格）
                const SizeType lineLength =
                    ((length - offset) < safePerLine) ? (length - offset) : safePerLine;
                for (SizeType index = 0; index < safePerLine; ++index)
                {
                    if (index % 8 == 0 && index != 0)
                    {
                        result.Append(' ');
                    }
                    if (index < lineLength)
                    {
                        result.Append(HexDigit(bytes[offset + index] >> 4));
                        result.Append(HexDigit(bytes[offset + index] & 0x0F));
                        result.Append(' ');
                    }
                    else
                    {
                        result.Append("   ");
                    }
                }
                // ASCII 列
                result.Append(" |");
                for (SizeType index = 0; index < lineLength; ++index)
                {
                    const Byte current = bytes[offset + index];
                    result.Append((current >= 0x20u && current <= 0x7Eu)
                                      ? static_cast<char>(current)
                                      : '.');
                }
                result.Append("|");
                result.Append('\n');
                if (length == 0)
                {
                    break;   // 空输入只输出一行偏移
                }
            }
            return result;
        }

        /// <summary>生成 hexdump 文本（列表重载）。</summary>
        /// <param name="data">数据列表。</param>
        /// <param name="baseAddress">偏移基数。</param>
        /// <param name="bytesPerLine">每行字节数。</param>
        /// <returns>多行文本。</returns>
        [[nodiscard]] static String Dump(const Collections::List<Byte>& data,
                                         UInt32 baseAddress = 0,
                                         SizeType bytesPerLine = DefaultBytesPerLine)
        {
            return Dump(data.Data(), data.Count(), baseAddress, bytesPerLine);
        }

    private:
        /// <summary>追加 8 位十六进制地址（大写，零填充）。</summary>
        /// <param name="target">目标文本。</param>
        /// <param name="address">地址。</param>
        static void AppendAddress(String& target, UInt32 address)
        {
            static const char* digits = "0123456789ABCDEF";
            char buffer[8];
            for (int i = 0; i < 8; ++i)
            {
                buffer[i] = digits[(address >> ((7 - i) * 4)) & 0x0F];
            }
            target.Append(buffer, 8);
        }

        /// <summary>单个十六进制数字。</summary>
        /// <param name="value">0..15。</param>
        /// <returns>数字字符。</returns>
        [[nodiscard]] static char HexDigit(UInt32 value) noexcept
        {
            static const char* digits = "0123456789ABCDEF";
            return digits[value & 0x0F];
        }
    };
}  // namespace ASL::Diagnostics
