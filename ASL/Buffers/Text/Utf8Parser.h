#pragma once

// ============================================================================
//  ASL/Buffers/Text/Utf8Parser.h
//  从 UTF-8 字节直接解析标量（对应 System.Buffers.Text.Utf8Parser）
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 不构造临时 std::string，也不依赖 locale：直接用 std::from_chars；
//  * 通过 bytesConsumed 告诉调用方"吃掉了多少字节"，方便在协议解析里循环
//    处理连续字段（例如 "12 34 56"）；
//  * 除了 bool 版 TryParse，还提供返回 OperationStatus 的版本：网络场景下
//    需要区分"数据不够，继续收"与"数据非法，断开连接"。
// ============================================================================

#include "../../Collections/Span.h"
#include "../../Core/Types.h"
#include "../OperationStatus.h"

#include <charconv>
#include <cstring>

namespace ASL::Buffers::Text
{
    /// <summary>类型 <c>Utf8Parser</c>：职责与用法见下列公开成员。</summary>
    class Utf8Parser
    {
    private:
        /// <summary>保存 <c>MaxTokenLength</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MaxTokenLength = 48;

        /// <summary>把源数据里的一段"可能的数字"复制到栈上（from_chars 要求连续内存）</summary>
        [[nodiscard]] static SizeType CopyToken(Collections::Span<const Byte> source, char* buffer,
                                             SizeType capacity) noexcept
        {
            SizeType length = source.Count() < capacity - 1 ? source.Count() : capacity - 1;
            for (SizeType i = 0; i < length; ++i)
            {
                buffer[i] = static_cast<char>(source[i]);
            }
            buffer[length] = '\0';
            return length;
        }

        /// <summary>失败时判断是不是"源数据被截断"（用于区分 NeedMoreData / InvalidData）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool LooksTruncated(Collections::Span<const Byte> source) noexcept
        {
            if (source.IsEmpty())
            {
                return true;
            }
            Byte last = source[source.Count() - 1];
            // 以数字、符号、小数点、指数标记结尾时，很可能只是还没读完
            return (last >= '0' && last <= '9') || last == '+' || last == '-' || last == '.' ||
                   last == 'e' || last == 'E';
        }

        template <typename T>
        [[nodiscard]] static OperationStatus ParseInteger(Collections::Span<const Byte> source,
                                                          T& value, SizeType& bytesConsumed,
                                                          bool hexadecimal, bool isSigned) noexcept
        {
            char buffer[MaxTokenLength];
            SizeType length = CopyToken(source, buffer, sizeof(buffer));
            if (length == 0)
            {
                bytesConsumed = 0;
                return OperationStatus::NeedMoreData;
            }

            const char* begin = buffer;
            const char* end = buffer + length;
            bool negative = false;
            if (isSigned && *begin == '-')
            {
                negative = true;
                ++begin;
            }
            else if (isSigned && *begin == '+')
            {
                ++begin;
            }
            if (begin == end)
            {
                bytesConsumed = 0;
                return OperationStatus::NeedMoreData;
            }

            T parsed{};
            std::from_chars_result result{};
            if (hexadecimal)
            {
                // from_chars 的 base 16 不接受 0x 前缀，也不接受负号：手工处理
                UInt64 magnitude = 0;
                const char* cursor = begin;
                for (; cursor != end; ++cursor)
                {
                    char character = *cursor;
                    UInt32 digit = 0;
                    if (character >= '0' && character <= '9')
                    {
                        digit = static_cast<UInt32>(character - '0');
                    }
                    else if (character >= 'a' && character <= 'f')
                    {
                        digit = static_cast<UInt32>(character - 'a') + 10;
                    }
                    else if (character >= 'A' && character <= 'F')
                    {
                        digit = static_cast<UInt32>(character - 'A') + 10;
                    }
                    else
                    {
                        break;
                    }
                    magnitude = (magnitude << 4) | digit;
                }
                if (cursor == begin)
                {
                    bytesConsumed = 0;
                    return LooksTruncated(source) ? OperationStatus::NeedMoreData
                                                  : OperationStatus::InvalidData;
                }
                value = static_cast<T>(magnitude);
                bytesConsumed = static_cast<SizeType>(cursor - buffer);
                return OperationStatus::Done;
            }

            result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc())
            {
                bytesConsumed = 0;
                return LooksTruncated(source) ? OperationStatus::NeedMoreData
                                              : OperationStatus::InvalidData;
            }
            // 手工负号：from_chars 只处理无符号部分
            value = negative ? static_cast<T>(static_cast<T>(0) - parsed) : parsed;
            bytesConsumed = static_cast<SizeType>(result.ptr - buffer);
            return OperationStatus::Done;
        }

        template <typename T>
        [[nodiscard]] static OperationStatus ParseFloating(Collections::Span<const Byte> source,
                                                           T& value, SizeType& bytesConsumed) noexcept
        {
            char buffer[MaxTokenLength];
            SizeType length = CopyToken(source, buffer, sizeof(buffer));
            if (length == 0)
            {
                bytesConsumed = 0;
                return OperationStatus::NeedMoreData;
            }
            // from_chars 不接受前导 '+'，先手工跳过
            const char* begin = buffer;
            const char* end = buffer + length;
            if (*begin == '+')
            {
                ++begin;
            }
            if (begin == end)
            {
                bytesConsumed = 0;
                return OperationStatus::NeedMoreData;
            }

            T parsed{};
            std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc())
            {
                bytesConsumed = 0;
                return LooksTruncated(source) ? OperationStatus::NeedMoreData
                                              : OperationStatus::InvalidData;
            }
            value = parsed;
            // result.ptr 相对 begin，减 buffer 得到的长度已包含可能被跳过的 '+'
            bytesConsumed = static_cast<SizeType>(result.ptr - buffer);
            return OperationStatus::Done;
        }

    public:
        // --------------------------------------------------------------------
        // 整数
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, Int32& value,
                                            SizeType& bytesConsumed, char format = 'D') noexcept
        {
            OperationStatus status = ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', true);
            return status == OperationStatus::Done;
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, Int64& value,
                                            SizeType& bytesConsumed, char format = 'D') noexcept
        {
            OperationStatus status = ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', true);
            return status == OperationStatus::Done;
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, UInt32& value,
                                            SizeType& bytesConsumed, char format = 'D') noexcept
        {
            OperationStatus status = ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', false);
            return status == OperationStatus::Done;
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, UInt64& value,
                                            SizeType& bytesConsumed, char format = 'D') noexcept
        {
            OperationStatus status = ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', false);
            return status == OperationStatus::Done;
        }

        // --------------------------------------------------------------------
        // 浮点
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, double& value,
                                            SizeType& bytesConsumed) noexcept
        {
            return ParseFloating(source, value, bytesConsumed) == OperationStatus::Done;
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, float& value,
                                            SizeType& bytesConsumed) noexcept
        {
            return ParseFloating(source, value, bytesConsumed) == OperationStatus::Done;
        }

        // --------------------------------------------------------------------
        // 布尔：接受 True/False（不区分大小写，与 .NET 一致）
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(Collections::Span<const Byte> source, bool& value,
                                            SizeType& bytesConsumed) noexcept
        {
            if (source.Count() < 4)
            {
                return false;
            }
            auto lower = [&source](SizeType index) noexcept -> char
            {
                Byte character = source[index];
                return (character >= 'A' && character <= 'Z') ? static_cast<char>(character - 'A' + 'a')
                                                              : static_cast<char>(character);
            };
            if (lower(0) == 't' && lower(1) == 'r' && lower(2) == 'u' && lower(3) == 'e')
            {
                value = true;
                bytesConsumed = 4;
                return true;
            }
            if (source.Count() >= 5 && lower(0) == 'f' && lower(1) == 'a' && lower(2) == 'l' &&
                lower(3) == 's' && lower(4) == 'e')
            {
                value = false;
                bytesConsumed = 5;
                return true;
            }
            return false;
        }

        // --------------------------------------------------------------------
        // 带状态版本
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryParseStatus</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static OperationStatus TryParseStatus(Collections::Span<const Byte> source,
                                                            Int32& value, SizeType& bytesConsumed,
                                                            char format = 'D') noexcept
        {
            return ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', true);
        }

        /// <summary>函数 <c>TryParseStatus</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static OperationStatus TryParseStatus(Collections::Span<const Byte> source,
                                                            Int64& value, SizeType& bytesConsumed,
                                                            char format = 'D') noexcept
        {
            return ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', true);
        }

        /// <summary>函数 <c>TryParseStatus</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static OperationStatus TryParseStatus(Collections::Span<const Byte> source,
                                                            UInt64& value, SizeType& bytesConsumed,
                                                            char format = 'D') noexcept
        {
            return ParseInteger(source, value, bytesConsumed, format == 'X' || format == 'x', false);
        }

        /// <summary>函数 <c>TryParseStatus</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="bytesConsumed">输入参数 <c>bytesConsumed</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static OperationStatus TryParseStatus(Collections::Span<const Byte> source,
                                                            double& value, SizeType& bytesConsumed) noexcept
        {
            return ParseFloating(source, value, bytesConsumed);
        }
    };
}  // namespace ASL::Buffers::Text
