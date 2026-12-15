#pragma once

// ============================================================================
//  ASL/Buffers/Text/Utf8Formatter.h
//  把标量直接写成 UTF-8 字节（对应 System.Buffers.Text.Utf8Formatter）
//
//  为什么不用 snprintf / std::to_string
//  --------------------------------------------------------------------------
//  * snprintf 会受当前 locale 影响（小数点可能变成逗号），而这类格式化几乎
//    都用在协议与文件里，必须与 locale 无关；
//  * std::to_string 会先分配一个 std::string；
//  * 这里直接往调用方给的 Span 里写，零分配、无异常、可预测。
//
//  格式字符（与 .NET 的 StandardFormat 对应）
//  --------------------------------------------------------------------------
//    'D' / 0  —— 十进制（整数默认）
//    'X'      —— 十六进制大写
//    'x'      —— 十六进制小写
//    'G'      —— 最短往返表示（浮点默认）
//    'F'      —— 定点表示，配合 precision 指定小数位
// ============================================================================

#include "../../Collections/Span.h"
#include "../../Core/Types.h"

#include <charconv>
#include <cstdio>
#include <cstring>
#include <type_traits>

namespace ASL::Buffers::Text
{
    /// <summary>类型 <c>Utf8Formatter</c>：职责与用法见下列公开成员。</summary>
    class Utf8Formatter
    {
    private:
        /// <summary>十进制/十六进制的通用整数写出；返回 false 表示缓冲区不够</summary>
        [[nodiscard]] static bool WriteUnsigned(UInt64 value, Collections::Span<Byte> destination,
                                                 SizeType& bytesWritten, UInt32 radix, bool uppercase,
                                                 Int32 minimumDigits) noexcept
        {
            Byte temporary[24];
            SizeType length = 0;
            const char* alphabet = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";

            if (value == 0)
            {
                temporary[length++] = '0';
            }
            while (value != 0)
            {
                temporary[length++] = static_cast<Byte>(alphabet[value % radix]);
                value /= radix;
            }
            // 补足最小宽度（.NET 的 D2 / X4 语义）
            while (minimumDigits > 0 && length < static_cast<SizeType>(minimumDigits))
            {
                temporary[length++] = '0';
            }
            if (destination.Count() < length)
            {
                return false;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                destination[i] = temporary[length - 1 - i];
            }
            bytesWritten = length;
            return true;
        }

        template <typename T>
        [[nodiscard]] static bool FormatSigned(T value, Collections::Span<Byte> destination,
                                               SizeType& bytesWritten, char format,
                                               Int32 minimumDigits) noexcept
        {
            if (format == 'X' || format == 'x')
            {
                // 负数按补码的位模式输出（与 .NET 一致）
                using Unsigned = std::make_unsigned_t<T>;
                return WriteUnsigned(static_cast<UInt64>(static_cast<Unsigned>(value)), destination,
                                     bytesWritten, 16, format == 'X', minimumDigits);
            }
            bool negative = value < 0;
            UInt64 magnitude = negative
                                   ? static_cast<UInt64>(0) - static_cast<UInt64>(static_cast<Int64>(value))
                                   : static_cast<UInt64>(value);
            if (!negative)
            {
                return WriteUnsigned(magnitude, destination, bytesWritten, 10, false, minimumDigits);
            }

            Byte temporary[24];
            SizeType length = 0;
            if (magnitude == 0)
            {
                temporary[length++] = '0';
            }
            while (magnitude != 0)
            {
                temporary[length++] = static_cast<Byte>('0' + (magnitude % 10));
                magnitude /= 10;
            }
            while (minimumDigits > 0 && length < static_cast<SizeType>(minimumDigits))
            {
                temporary[length++] = '0';
            }
            if (destination.Count() < length + 1)
            {
                return false;
            }
            destination[0] = '-';
            for (SizeType i = 0; i < length; ++i)
            {
                destination[1 + i] = temporary[length - 1 - i];
            }
            bytesWritten = length + 1;
            return true;
        }

        template <typename T>
        [[nodiscard]] static bool FormatFloating(T value, Collections::Span<Byte> destination,
                                                 SizeType& bytesWritten, char format,
                                                 Int32 precision) noexcept
        {
            char buffer[64];
            std::to_chars_result result{};
            if (format == 'F' && precision >= 0)
            {
                result = std::to_chars(buffer, buffer + sizeof(buffer), value,
                                       std::chars_format::fixed, precision);
            }
            else if (format == 'E' || format == 'e')
            {
                result = std::to_chars(buffer, buffer + sizeof(buffer), value,
                                       std::chars_format::scientific, precision < 0 ? 6 : precision);
            }
            else
            {
                // 'G' / 0：最短往返表示
                result = std::to_chars(buffer, buffer + sizeof(buffer), value);
            }
            if (result.ec != std::errc())
            {
                return false;
            }
            SizeType length = static_cast<SizeType>(result.ptr - buffer);
            if (destination.Count() < length)
            {
                return false;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                destination[i] = static_cast<Byte>(buffer[i]);
            }
            bytesWritten = length;
            return true;
        }

    public:
        // --------------------------------------------------------------------
        // 有符号 / 无符号整数
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="minimumDigits">输入参数 <c>minimumDigits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(Int32 value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten, char format = 'D',
                                             Int32 minimumDigits = -1) noexcept
        {
            return FormatSigned(value, destination, bytesWritten, format, minimumDigits);
        }

        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="minimumDigits">输入参数 <c>minimumDigits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(Int64 value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten, char format = 'D',
                                             Int32 minimumDigits = -1) noexcept
        {
            return FormatSigned(value, destination, bytesWritten, format, minimumDigits);
        }

        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="minimumDigits">输入参数 <c>minimumDigits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(UInt32 value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten, char format = 'D',
                                             Int32 minimumDigits = -1) noexcept
        {
            if (format == 'X' || format == 'x')
            {
                return WriteUnsigned(value, destination, bytesWritten, 16, format == 'X', minimumDigits);
            }
            return WriteUnsigned(value, destination, bytesWritten, 10, false, minimumDigits);
        }

        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="minimumDigits">输入参数 <c>minimumDigits</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(UInt64 value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten, char format = 'D',
                                             Int32 minimumDigits = -1) noexcept
        {
            if (format == 'X' || format == 'x')
            {
                return WriteUnsigned(value, destination, bytesWritten, 16, format == 'X', minimumDigits);
            }
            return WriteUnsigned(value, destination, bytesWritten, 10, false, minimumDigits);
        }

        // --------------------------------------------------------------------
        // 浮点
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="precision">输入参数 <c>precision</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(double value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten, char format = 'G',
                                             Int32 precision = -1) noexcept
        {
            return FormatFloating(value, destination, bytesWritten, format, precision);
        }

        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="precision">输入参数 <c>precision</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(float value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten, char format = 'G',
                                             Int32 precision = -1) noexcept
        {
            return FormatFloating(value, destination, bytesWritten, format, precision);
        }

        // --------------------------------------------------------------------
        // 布尔：与 .NET 一样输出 "True" / "False"
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryFormat</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="bytesWritten">输入参数 <c>bytesWritten</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryFormat(bool value, Collections::Span<Byte> destination,
                                             SizeType& bytesWritten) noexcept
        {
            const char* text = value ? "True" : "False";
            SizeType length = std::strlen(text);
            if (destination.Count() < length)
            {
                return false;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                destination[i] = static_cast<Byte>(text[i]);
            }
            bytesWritten = length;
            return true;
        }

        /// <summary>任意字节串（等价于 .NET 的 TryFormat(ReadOnlySpan&lt;char&gt;) 的字节版）</summary>
        [[nodiscard]] static bool TryFormat(Collections::Span<const Byte> value,
                                             Collections::Span<Byte> destination,
                                             SizeType& bytesWritten) noexcept
        {
            if (destination.Count() < value.Count())
            {
                return false;
            }
            if (value.Count() > 0)
            {
                std::memcpy(destination.Data(), value.Data(), value.Count());
            }
            bytesWritten = value.Count();
            return true;
        }
    };
}  // namespace ASL::Buffers::Text
