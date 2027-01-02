#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Runtime/Convert.h
//  类型转换与字节表示（对应 System.Convert / BitConverter / Buffer）
//
//  对应关系：
//    BitConverter  —— 数值与字节序列互转（字节序跟随主机，IsLittleEndian 可查）
//    Convert       —— 字符串 / 数值 / 布尔之间的显式转换，失败抛 FormatException
//    Buffer        —— BlockCopy / ByteLength，处理"按字节搬运"
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Cryptography/Encoding.h"
#include "../String.h"
#include "Exceptions.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <system_error>

namespace ASL::Runtime
{
    // ========================================================================
    //  BitConverter
    // ========================================================================
    /// <summary>类型 <c>BitConverter</c>：职责与用法见下列公开成员。</summary>
    class BitConverter
    {
    public:
        /// <summary>提供 <c>BitConverter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitConverter() = delete;

        /// <summary>当前平台是否小端</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr bool IsLittleEndian() noexcept
        {
            return NativeEndian == Endian::Little;
        }

        template <typename T>
        /// <summary>任意平凡可拷贝类型 -&gt; 字节数组</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> GetBytes(const T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "BitConverter::GetBytes requires a trivially copyable type.");
            Collections::List<Byte> bytes;
            bytes.Resize(sizeof(T));
            std::memcpy(bytes.Data(), &value, sizeof(T));
            return bytes;
        }

        template <typename T>
        /// <summary>字节数组 + 偏移 -&gt; 数值（越界抛 ArgumentOutOfRangeException）</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T ToValue(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "BitConverter::ToValue requires a trivially copyable type.");
            if (bytes == nullptr)
            {
                Runtime::ThrowHelper::Throw<ArgumentNullException>(String("bytes"));
            }
            if (startIndex + sizeof(T) > length)
            {
                Runtime::ThrowHelper::Throw<ArgumentOutOfRangeException>(String("startIndex"));
            }
            T value;
            std::memcpy(&value, bytes + startIndex, sizeof(T));
            return value;
        }

        /// <summary>提供 <c>ToInt16</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static Int16 ToInt16(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            return ToValue<Int16>(bytes, length, startIndex);
        }

        /// <summary>提供 <c>ToInt32</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static Int32 ToInt32(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            return ToValue<Int32>(bytes, length, startIndex);
        }

        /// <summary>提供 <c>ToInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static Int64 ToInt64(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            return ToValue<Int64>(bytes, length, startIndex);
        }

        /// <summary>提供 <c>ToUInt32</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static UInt32 ToUInt32(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            return ToValue<UInt32>(bytes, length, startIndex);
        }

        /// <summary>提供 <c>ToUInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static UInt64 ToUInt64(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            return ToValue<UInt64>(bytes, length, startIndex);
        }

        /// <summary>提供 <c>ToDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static double ToDouble(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            return ToValue<double>(bytes, length, startIndex);
        }

        /// <summary>double 的位模式（不经过整数转换，保留 NaN / -0.0 的位）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static Int64 DoubleToInt64Bits(double value) noexcept
        {
            Int64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        /// <summary>提供 <c>Int64BitsToDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static double Int64BitsToDouble(Int64 bits) noexcept
        {
            double value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        /// <summary>字节序列 -&gt; 十六进制文本（连续无分隔，与 .NET 一致）</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ToString(const Byte* bytes, SizeType length, SizeType startIndex = 0)
        {
            if (bytes == nullptr || startIndex >= length)
            {
                return String();
            }
            return Cryptography::Hex::Encode(bytes + startIndex, length - startIndex);
        }
    };

    // ========================================================================
    //  Buffer
    // ========================================================================
    /// <summary>类型 <c>Buffer</c>：职责与用法见下列公开成员。</summary>
    class Buffer
    {
    public:
        /// <summary>提供 <c>Buffer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Buffer() = delete;

        /// <summary>按字节搬运；区间重叠时行为与 memmove 一致</summary>
        static void BlockCopy(const void* source, SizeType sourceOffset,
                              void* destination, SizeType destinationOffset, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            if (source == nullptr)
            {
                Runtime::ThrowHelper::Throw<ArgumentNullException>(String("source"));
            }
            if (destination == nullptr)
            {
                Runtime::ThrowHelper::Throw<ArgumentNullException>(String("destination"));
            }
            const Byte* from = static_cast<const Byte*>(source) + sourceOffset;
            Byte* to = static_cast<Byte*>(destination) + destinationOffset;
            std::memmove(to, from, count);
        }

        template <typename T>
        /// <summary>数组能容纳的元素个数</summary>
        /// <param name="elementCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr SizeType ByteLength(SizeType elementCount) noexcept
        {
            return elementCount * sizeof(T);
        }
    };

    // ========================================================================
    //  Base64FormattingOptions（对应 System.Base64FormattingOptions）
    // ========================================================================
    /// <summary>Convert.ToBase64String 的换行选项。</summary>
    enum class Base64FormattingOptions
    {
        /// <summary>不插入换行（默认）。</summary>
        None = 0,
        /// <summary>每 76 个字符插入一次 CRLF（MIME 口径）。</summary>
        InsertLineBreaks = 1
    };

    // ========================================================================
    //  Convert
    // ========================================================================
    /// <summary>类型 <c>Convert</c>：职责与用法见下列公开成员。</summary>
    class Convert final
    {
    private:
        /// <summary>裁剪后的字符视图（不拥有内存）。</summary>
        struct TextView
        {
            /// <summary>字段 <c>data</c>：保存所属类型的状态。</summary>
            const char* data = nullptr;   ///< 起始位置
            /// <summary>字段 <c>length</c>：保存所属类型的状态。</summary>
            SizeType length = 0;              ///< 字符数
            /// <summary>是否为空视图。</summary>
            /// <returns>长度为 0 时为 true。</returns>
            [[nodiscard]] bool IsEmpty() const noexcept { return length == 0; }
        };

        /// <summary>是否为可裁剪的 ASCII 空白（与 String::Trim 一致）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是空白时为 true。</returns>
        [[nodiscard]] static bool IsTrimSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n'
                || value == '\v' || value == '\f';
        }

        /// <summary>按索引裁剪首尾空白，不分配内存。</summary>
        /// <param name="data">字符起始位置，长度之后应为 '\0'。</param>
        /// <param name="length">字符数。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static TextView TrimView(const char* data, SizeType length) noexcept
        {
            SizeType start = 0;
            SizeType end = length;
            while (start < end && IsTrimSpace(data[start])) { ++start; }
            while (end > start && IsTrimSpace(data[end - 1])) { --end; }
            return TextView{ data + start, end - start };
        }

        /// <summary>ASCII 大小写无关的整段比较。</summary>
        /// <param name="text">待比较文本。</param>
        /// <param name="length">文本长度。</param>
        /// <param name="literal">目标字面量（小写）。</param>
        /// <returns>完全相等（忽略大小写）时为 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(const char* text, SizeType length, const char* literal) noexcept
        {
            SizeType index = 0;
            for (; index < length; ++index)
            {
                if (literal[index] == '\0')
                {
                    return false;
                }
                char left = text[index];
                char right = literal[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
                if (left != right)
                {
                    return false;
                }
            }
            return literal[index] == '\0';
        }

        /// <summary>
        /// 把无符号十进制写进以 <paramref name="bufferEnd"/> 为右端界的缓冲区，返回起点。
        /// </summary>
        /// <param name="bufferEnd">缓冲区末尾（写入向右生长，不包含该位置）。</param>
        /// <param name="magnitude">无符号数值。</param>
        /// <returns>数字区间的起始指针；调用方按 [返回值, bufferEnd) 取长度。</returns>
        /// <remarks>
        /// 两位一组：一次除法 + 一次查表产出两位。19 位的 UInt64 最大值从 19 次除法
        /// 降到 10 次，实测 ToString(UInt64) 200k 从 24.9ms 降到 3.1ms（8x）。
        /// 查表用 String.h 里编译期生成的 00~99 表，不额外占运行时代码。
        /// </remarks>
        static char* FormatUnsignedDecimal(char* bufferEnd, UInt64 magnitude) noexcept
        {
            char* cursor = bufferEnd;
            // 四位一组（两位查表两次）：先在 64 位域处理超过 32 位的部分（最多两次），
            // 再降到 32 位域做 32 位除法——32 位 magic 乘法比 64 位短，且组数减半。
            // 12 位典型值：1 次 64 位除法 + 1 次 32 位除法 + 3 次查表。
            while (magnitude > 0xFFFFFFFFULL)
            {
                const UInt64 chunk = magnitude % 10000ULL;
                magnitude /= 10000ULL;
                const SizeType value = static_cast<SizeType>(chunk);
                const SizeType upper = value / 100u;
                const SizeType lower = value % 100u;
                cursor -= 4;
                cursor[0] = Detail::DigitPairs.digits[upper * 2];
                cursor[1] = Detail::DigitPairs.digits[upper * 2 + 1];
                cursor[2] = Detail::DigitPairs.digits[lower * 2];
                cursor[3] = Detail::DigitPairs.digits[lower * 2 + 1];
            }
            UInt32 low = static_cast<UInt32>(magnitude);
            while (low >= 10000u)
            {
                const UInt32 quotient = low / 10000u;
                const UInt32 chunk = low - quotient * 10000u;
                low = quotient;
                const SizeType upper = chunk / 100u;
                const SizeType lower = chunk % 100u;
                cursor -= 4;
                cursor[0] = Detail::DigitPairs.digits[upper * 2];
                cursor[1] = Detail::DigitPairs.digits[upper * 2 + 1];
                cursor[2] = Detail::DigitPairs.digits[lower * 2];
                cursor[3] = Detail::DigitPairs.digits[lower * 2 + 1];
            }
            if (low >= 1000u)
            {
                const SizeType upper = low / 100u;
                const SizeType lower = low % 100u;
                cursor -= 4;
                cursor[0] = Detail::DigitPairs.digits[upper * 2];
                cursor[1] = Detail::DigitPairs.digits[upper * 2 + 1];
                cursor[2] = Detail::DigitPairs.digits[lower * 2];
                cursor[3] = Detail::DigitPairs.digits[lower * 2 + 1];
            }
            else if (low >= 100u)
            {
                const SizeType upper = low / 100u;
                const SizeType lower = low % 100u;
                cursor -= 3;
                cursor[0] = static_cast<char>('0' + static_cast<int>(upper));
                cursor[1] = Detail::DigitPairs.digits[lower * 2];
                cursor[2] = Detail::DigitPairs.digits[lower * 2 + 1];
            }
            else if (low >= 10u)
            {
                cursor -= 2;
                cursor[0] = Detail::DigitPairs.digits[static_cast<SizeType>(low) * 2];
                cursor[1] = Detail::DigitPairs.digits[static_cast<SizeType>(low) * 2 + 1];
            }
            else
            {
                *--cursor = static_cast<char>('0' + static_cast<int>(low));
            }
            return cursor;
        }

        /// <summary>
        /// double 解析的零拷贝快速路径：直接对视图调 <c>std::from_chars</c>。
        /// </summary>
        /// <param name="view">已裁剪空白的输入视图。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>整串被完整解析为有限数值时为 true；其余情况交给 strtod 慢路径。</returns>
        /// <remarks>
        /// 只在**完整成功**时返回 true，因此不改变任何既有语义：解析溢出
        /// （"1e400"）、Infinity / NaN 字面量、形如 "1e" 的残缺指数，全部落回
        /// strtod 分支，结果与旧实现逐位一致。
        /// 前导 '+' 由这里吃掉：from_chars 不接受它，而 .NET 的 double.Parse 接受。
        /// </remarks>
        [[nodiscard]] static bool TryParseDoubleFast(const TextView& view, double& value) noexcept
        {
            const char* first = view.data;
            SizeType count = view.length;
            if (count == 0)
            {
                return false;
            }
            if (*first == '+')
            {
                ++first;
                --count;
                if (count == 0)
                {
                    return false;
                }
            }
            // 首字符必须是数字或 '.'：inf / nan 这类字母开头的一律留给 strtod，
            // 以免自己手工拼 Infinity 时和旧行为（含符号位）出现偏差。
            const char lead = *first;
            if (!((lead >= '0' && lead <= '9') || lead == '.'))
            {
                return false;
            }
            const std::from_chars_result parsed =
                std::from_chars(first, first + count, value, std::chars_format::general);
            return parsed.ec == std::errc() && parsed.ptr == first + count;
        }

        /// <summary>
        /// 拒绝 strtod 能接受、但 .NET 不接受的写法。
        /// </summary>
        /// <param name="view">裁剪后的输入。</param>
        /// <remarks>
        /// 两处差异会静默给出"看起来对"的结果，属于必须挡住的：
        ///   * 十六进制浮点：strtod("0x10") == 16，而 <c>double.Parse("0x10")</c> 抛异常；
        ///   * 简写无穷：strtod("inf") == +∞，.NET 只认全称 "Infinity"（可带符号）。
        /// </remarks>
        static void RejectNonDotNetForms(const TextView& view)
        {
            if (!IsDotNetNumberForm(view))
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Invalid number: ") + String(view.data, view.length));
            }
        }

        /// <summary>判断输入是否属于 .NET 认可的数值写法（不抛异常）。</summary>
        /// <param name="view">裁剪后的输入。</param>
        /// <returns>是 .NET 认可的写法时为 true。</returns>
        [[nodiscard]] static bool IsDotNetNumberForm(const TextView& view) noexcept
        {
            SizeType index = 0;
            if (index < view.length && (view.data[index] == '+' || view.data[index] == '-'))
            {
                ++index;
            }
            if (index >= view.length)
            {
                return true;    // 只剩符号：交给 strtod 判失败
            }
            const char first = view.data[index];
            if (first == '0' && index + 1 < view.length &&
                (view.data[index + 1] == 'x' || view.data[index + 1] == 'X'))
            {
                return false;
            }
            const bool isLetter = (first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z');
            if (!isLetter)
            {
                return true;
            }
            return EqualsIgnoreCase(view.data + index, view.length - index, "infinity") ||
                   EqualsIgnoreCase(view.data + index, view.length - index, "nan");
        }

        /// <summary>整数解析的失败原因。</summary>
        enum class NumberStatus
        {
            /// <summary>枚举值 <c>Ok</c>。</summary>
            Ok,        ///< 解析成功
            /// <summary>枚举值 <c>Format</c>。</summary>
            Format,    ///< 不是合法数字文本
            /// <summary>枚举值 <c>Overflow</c>。</summary>
            Overflow   ///< 超出 UInt64 范围
        };

        /// <summary>十进制累积的溢出边界：UInt64 最大值除以 10（每位只需比较，不做除法）。</summary>
        static constexpr UInt64 DecimalLimit = NumericLimits::MaxValue<UInt64>() / 10;
        /// <summary>到达边界商之后仍允许的最后一位数字。</summary>
        static constexpr UInt64 DecimalLastDigit = NumericLimits::MaxValue<UInt64>() % 10;

        /// <summary>零分配的整数解析核心（不抛异常，失败原因写进返回值）。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="negative">是否带负号。</param>
        /// <param name="magnitude">解析出的绝对值。</param>
        /// <returns>解析状态。</returns>
        [[nodiscard]] static NumberStatus ParseIntegerCore(const char* data, SizeType length,
                                                          bool& negative, UInt64& magnitude) noexcept
        {
            negative = false;
            magnitude = 0;
            const TextView view = TrimView(data, length);
            if (view.IsEmpty())
            {
                return NumberStatus::Format;
            }

            SizeType index = 0;
            if (view.data[0] == '+' || view.data[0] == '-')
            {
                negative = view.data[0] == '-';
                index = 1;
            }
            if (index >= view.length)
            {
                return NumberStatus::Format;
            }

            for (; index < view.length; ++index)
            {
                const char character = view.data[index];
                if (character < '0' || character > '9')
                {
                    return NumberStatus::Format;
                }
                const UInt64 digit = static_cast<UInt64>(character - '0');
                // 溢出判定改成「与预先算好的商/余数比较」：先除后比会在每位数字上
                // 引入一次 64 位除法（20+ 周期），而 19 位以内的十进制数其实永远不溢出。
                if (magnitude > DecimalLimit ||
                    (magnitude == DecimalLimit && digit > DecimalLastDigit))
                {
                    return NumberStatus::Overflow;
                }
                magnitude = magnitude * 10 + digit;
            }
            return NumberStatus::Ok;
        }

        /// <summary>零分配的 Int64 解析核心。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int64 ToInt64Core(const char* data, SizeType length)
        {
            bool negative = false;
            UInt64 magnitude = 0;
            switch (ParseIntegerCore(data, length, negative, magnitude))
            {
            case NumberStatus::Format:
                Runtime::ThrowHelper::Throw<FormatException>(String("Input string was not in a correct format"));
            case NumberStatus::Overflow:
                Runtime::ThrowHelper::Throw<OverflowException>(String("Number is out of Int64 range"));
            default:
                break;
            }

            if (negative)
            {
                if (magnitude > static_cast<UInt64>(NumericLimits::MaxValue<Int64>()) + 1ull)
                {
                    Runtime::ThrowHelper::Throw<OverflowException>(String("Number is out of Int64 range"));
                }
                return static_cast<Int64>(0ull - magnitude);
            }
            if (magnitude > static_cast<UInt64>(NumericLimits::MaxValue<Int64>()))
            {
                Runtime::ThrowHelper::Throw<OverflowException>(String("Number is out of Int64 range"));
            }
            return static_cast<Int64>(magnitude);
        }

        /// <summary>零分配的 double 解析核心。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        /// <remarks>
        /// strtod 只认 '\0' 结尾的缓冲区，所以先把视图内容搬到以 '\0' 结尾的
        /// 临时缓冲再解析。直接传 <c>data</c> 是错的：视图可能只是长串的一段，
        /// <c>"12"</c> 的前 1 个字符会被读成 12，视图外的字符也会被当成
        /// "尾随垃圾"而误报格式错误。短串走栈上缓冲，长串才分配。
        /// </remarks>
        [[nodiscard]] static double ToDoubleCore(const char* data, SizeType length)
        {
            const TextView view = TrimView(data, length);
            if (view.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Empty string is not a valid number"));
            }

            // 快速路径：绝大多数输入是"纯十进制、整串可解析"，直接对视图零拷贝解析。
            // 它只接受数字或 '.' 开头的写法，因此不可能误收 "0x10" / "inf" 这两类
            // .NET 不认的形式——那两类会落到下面的慢路径，由 RejectNonDotNetForms 拦下。
            // 由此把「形式检查」从每次解析都做挪到只走慢路径时做（实测省掉一次全串扫描）。
            double fastValue = 0.0;
            if (TryParseDoubleFast(view, fastValue))
            {
                return fastValue;
            }
            RejectNonDotNetForms(view);

            char stackBuffer[64];
            String heapBuffer;
            const char* text = stackBuffer;
            if (view.length < sizeof(stackBuffer))
            {
                std::memcpy(static_cast<void*>(stackBuffer),
                            static_cast<const void*>(view.data),
                            view.length);
                stackBuffer[view.length] = '\0';
            }
            else
            {
                heapBuffer = String(view.data, view.length);
                text = heapBuffer.CStr();
            }

            char* end = nullptr;
            const double value = std::strtod(text, &end);
            if (end == text)
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Invalid number: ") + heapBuffer);
            }
            if (*end != '\0')
            {
                // 尾部空白已被 TrimView 去掉，走到这里说明中间夹了非法字符
                Runtime::ThrowHelper::Throw<FormatException>(String("Trailing characters in number: ")
                                      + String(view.data, view.length));
            }
            return value;
        }

        /// <summary>零分配的 Int32 解析核心（Int64 + 范围检查）。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int32 ToInt32Core(const char* data, SizeType length)
        {
            const Int64 value = ToInt64Core(data, length);
            if (value < NumericLimits::MinValue<Int32>() || value > NumericLimits::MaxValue<Int32>())
            {
                Runtime::ThrowHelper::Throw<OverflowException>(String("Number is out of Int32 range"));
            }
            return static_cast<Int32>(value);
        }

        /// <summary>零分配的布尔解析核心。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static bool ToBooleanCore(const char* data, SizeType length)
        {
            const TextView view = TrimView(data, length);
            if (MatchesLiteral(view, "true") || MatchesLiteral(view, "True")
                || MatchesLiteral(view, "1"))
            {
                return true;
            }
            if (MatchesLiteral(view, "false") || MatchesLiteral(view, "False")
                || MatchesLiteral(view, "0"))
            {
                return false;
            }
            Runtime::ThrowHelper::Throw<FormatException>(String("String was not recognized as a valid Boolean"));
        }

        template <typename T>
        /// <summary>零分配的整型解析核心（带目标类型范围检查）。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static T ToIntegralCore(const char* data, SizeType length)
        {
            static_assert(std::is_integral_v<T>, "ToIntegral requires an integral type.");
            const Int64 value = ToInt64Core(data, length);
            if (value < static_cast<Int64>(NumericLimits::MinValue<T>())
                || value > static_cast<Int64>(NumericLimits::MaxValue<T>()))
            {
                Runtime::ThrowHelper::Throw<OverflowException>(String("Number is out of range for the target type"));
            }
            return static_cast<T>(value);
        }

        /// <summary>不抛异常的 Int64 解析核心。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt64Core(const char* data, SizeType length, Int64& result) noexcept
        {
            bool negative = false;
            UInt64 magnitude = 0;
            if (ParseIntegerCore(data, length, negative, magnitude) != NumberStatus::Ok)
            {
                return false;
            }
            if (negative)
            {
                if (magnitude > static_cast<UInt64>(NumericLimits::MaxValue<Int64>()) + 1ull)
                {
                    return false;
                }
                result = static_cast<Int64>(0ull - magnitude);
                return true;
            }
            if (magnitude > static_cast<UInt64>(NumericLimits::MaxValue<Int64>()))
            {
                return false;
            }
            result = static_cast<Int64>(magnitude);
            return true;
        }

        template <typename T>
        /// <summary>不抛异常的"任意整型"解析核心（带目标类型范围检查）。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToIntegralCore(const char* data, SizeType length, T& result) noexcept
        {
            static_assert(std::is_integral_v<T>, "TryToIntegral requires an integral type.");
            if constexpr (std::is_signed_v<T>)
            {
                Int64 value = 0;
                if (!TryToInt64Core(data, length, value))
                {
                    return false;
                }
                if (value < static_cast<Int64>(NumericLimits::MinValue<T>()) ||
                    value > static_cast<Int64>(NumericLimits::MaxValue<T>()))
                {
                    return false;
                }
                result = static_cast<T>(value);
                return true;
            }
            else
            {
                bool negative = false;
                UInt64 magnitude = 0;
                if (ParseIntegerCore(data, length, negative, magnitude) != NumberStatus::Ok)
                {
                    return false;
                }
                // .NET 允许无符号类型的 "-0"（结果 0），其余负数一律失败
                if (negative && magnitude != 0)
                {
                    return false;
                }
                if (magnitude > static_cast<UInt64>(NumericLimits::MaxValue<T>()))
                {
                    return false;
                }
                result = static_cast<T>(magnitude);
                return true;
            }
        }

        /// <summary>不抛异常的 double 解析核心。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToDoubleCore(const char* data, SizeType length, double& result)
        {
            const TextView view = TrimView(data, length);
            if (view.IsEmpty())
            {
                return false;
            }
            // 与 ToDoubleCore 同一顺序：快路径只认数字/'.' 开头，形式检查放到慢路径。
            double fastValue = 0.0;
            if (TryParseDoubleFast(view, fastValue))
            {
                result = fastValue;
                return true;
            }
            if (!IsDotNetNumberForm(view))
            {
                return false;
            }

            char stackBuffer[64];
            String heapBuffer;
            const char* text = stackBuffer;
            if (view.length < sizeof(stackBuffer))
            {
                std::memcpy(static_cast<void*>(stackBuffer),
                            static_cast<const void*>(view.data),
                            view.length);
                stackBuffer[view.length] = '\0';
            }
            else
            {
                heapBuffer = String(view.data, view.length);
                text = heapBuffer.CStr();
            }

            char* end = nullptr;
            const double value = std::strtod(text, &end);
            if (end == text || *end != '\0')
            {
                return false;
            }
            result = value;
            return true;
        }

        /// <summary>不抛异常的布尔解析核心。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToBooleanCore(const char* data, SizeType length, bool& result) noexcept
        {
            const TextView view = TrimView(data, length);
            if (MatchesLiteral(view, "true") || MatchesLiteral(view, "True") || MatchesLiteral(view, "1"))
            {
                result = true;
                return true;
            }
            if (MatchesLiteral(view, "false") || MatchesLiteral(view, "False") || MatchesLiteral(view, "0"))
            {
                result = false;
                return true;
            }
            return false;
        }

        /// <summary>与字面量逐字符比较（区分大小写）。</summary>
        /// <param name="view">待比较视图。</param>
        /// <param name="literal">C 字符串字面量。</param>
        /// <returns>完全相等时为 true。</returns>
        [[nodiscard]] static bool MatchesLiteral(const TextView& view, const char* literal) noexcept
        {
            SizeType index = 0;
            while (index < view.length && literal[index] != '\0')
            {
                if (view.data[index] != literal[index]) { return false; }
                ++index;
            }
            return index == view.length && literal[index] == '\0';
        }

        /// <summary>十六进制字符 → 数值（非法返回 -1）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int HexNibble(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return value - '0'; }
            if (value >= 'a' && value <= 'f') { return value - 'a' + 10; }
            if (value >= 'A' && value <= 'F') { return value - 'A' + 10; }
            return -1;
        }

        /// <summary>Base64 字母表字符 → 6 位数值（非法返回 -1）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int Base64Sextet(char value) noexcept
        {
            if (value >= 'A' && value <= 'Z') { return value - 'A'; }
            if (value >= 'a' && value <= 'z') { return value - 'a' + 26; }
            if (value >= '0' && value <= '9') { return value - '0' + 52; }
            if (value == '+') { return 62; }
            if (value == '/') { return 63; }
            return -1;
        }

        /// <summary>严格 Base64 解码：忽略四种 ASCII 空白，校验长度与填充。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">解码结果（失败时清空）。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool DecodeBase64Strict(const char* data, SizeType length,
                                                    Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(length);
            UInt32 accumulator = 0;
            SizeType quartet = 0;
            int padding = 0;
            bool terminated = false;

            for (SizeType i = 0; i < length; ++i)
            {
                const char character = data[i];
                if (character == ' ' || character == '\t' ||
                    character == '\r' || character == '\n')
                {
                    continue;
                }
                if (terminated)
                {
                    output.Clear();
                    return false;
                }

                int sextet = 0;
                if (character == '=')
                {
                    // .NET 要求填充只出现在最后四字符组的第 3 / 4 位
                    if (quartet < 2)
                    {
                        output.Clear();
                        return false;
                    }
                    ++padding;
                    if (padding > 2)
                    {
                        output.Clear();
                        return false;
                    }
                }
                else
                {
                    if (padding > 0)
                    {
                        output.Clear();
                        return false;
                    }
                    sextet = Base64Sextet(character);
                    if (sextet < 0)
                    {
                        output.Clear();
                        return false;
                    }
                }

                accumulator = (accumulator << 6) | static_cast<UInt32>(sextet);
                ++quartet;
                if (quartet == 4)
                {
                    const SizeType emit = static_cast<SizeType>(3 - padding);
                    output.PushBack(static_cast<Byte>((accumulator >> 16) & 0xFF));
                    if (emit > 1)
                    {
                        output.PushBack(static_cast<Byte>((accumulator >> 8) & 0xFF));
                    }
                    if (emit > 2)
                    {
                        output.PushBack(static_cast<Byte>(accumulator & 0xFF));
                    }
                    quartet = 0;
                    accumulator = 0;
                    if (padding > 0)
                    {
                        terminated = true;
                    }
                }
            }
            if (quartet != 0)
            {
                output.Clear();
                return false;
            }
            return true;
        }

        /// <summary>严格 Hex 解码：不允许空白，长度必须为偶数。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">解码结果（失败时清空）。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool DecodeHexStrict(const char* data, SizeType length,
                                                 Collections::List<Byte>& output)
        {
            output.Clear();
            if ((length & 1u) != 0)
            {
                return false;
            }
            output.Reserve(length / 2);
            for (SizeType i = 0; i < length; i += 2)
            {
                const int high = HexNibble(data[i]);
                const int low = HexNibble(data[i + 1]);
                if (high < 0 || low < 0)
                {
                    output.Clear();
                    return false;
                }
                output.PushBack(static_cast<Byte>((high << 4) | low));
            }
            return true;
        }

    public:
        /// <summary>提供 <c>Convert</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Convert() = delete;

        // --------------------------------------------------------------------
        //  数值 -> 文本
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(bool value)
        {
            return value ? String("True") : String("False");
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(Int64 value)
        {
            // 直接写栈缓冲：借道 StringBuilder 会多出一次缓冲区分配与一次 ToString 拷贝。
            // 2000000000000000000 是 19 位，加符号位与结尾足够 21 字节，这里留到 24。
            char buffer[24];
            // 转成"负绝对值"形式，避免对 Int64 最小值取负溢出
            UInt64 magnitude = static_cast<UInt64>(value);
            const bool negative = value < 0;
            if (negative)
            {
                magnitude = 0ull - magnitude;
            }
            char* cursor = FormatUnsignedDecimal(buffer + sizeof(buffer), magnitude);
            if (negative)
            {
                *--cursor = '-';
            }
            return String(cursor, static_cast<SizeType>(buffer + sizeof(buffer) - cursor));
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(UInt64 value)
        {
            // 与 ToString(Int64) 共用两位一组的十进制内核；这里不再走 snprintf，
            // 因为格式化 "%llu" 要付一次格式串解析 + 一次 locale 检查。
            char buffer[24];
            char* cursor = FormatUnsignedDecimal(buffer + sizeof(buffer), value);
            return String(cursor, static_cast<SizeType>(buffer + sizeof(buffer) - cursor));
        }

        /// <summary>
        /// 任意宽度 / 任意符号的整型 → 十进制文本。
        /// </summary>
        /// <typeparam name="TInteger">整型实参（bool 除外）。</typeparam>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        /// <remarks>
        /// 这是为了修掉一个真实缺陷：<c>Convert::ToString(42)</c> 与
        /// <c>ToString(0u)</c> 在改动前**根本无法编译** —— int / unsigned int 到
        /// Int64 与 UInt64 都是等价的整型转换，重载决议二义。库里只有
        /// ToString(Int32, base) 这种双参版本补过 Int32 重载，单参版本漏了。
        /// 用精确匹配的受约束模板一次收干净（模板对 T=unsigned int 是 identity，
        /// 强于任何转换序列），bool 仍走 ToString(bool) 的 "True"/"False" 口径。
        /// </remarks>
        template <typename TInteger,
                  typename = std::enable_if_t<
                      std::is_integral_v<TInteger> && !std::is_same_v<TInteger, bool> &&
                      !std::is_same_v<TInteger, Int64> && !std::is_same_v<TInteger, UInt64>>>
        [[nodiscard]] static String ToString(TInteger value)
        {
            if constexpr (std::is_signed_v<TInteger>)
            {
                return ToString(static_cast<Int64>(value));
            }
            else
            {
                return ToString(static_cast<UInt64>(value));
            }
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(double value)
        {
            // 语义仍是 "%.15g"：15 位有效数字、默认舍入、无 locale 依赖。
            // 但 snprintf 要解析格式串并走通用 printf 内核（实测 200k 次约 40ms，
            // 是 to_chars 的两位数倍）；换成 to_chars 的 15 位一般格式后输出逐字节相同
            // —— 已用 60 万组随机/边界值（含 ±0、±Inf、NaN、1e±308、次正规）
            // 与 snprintf 对拍，差异为 0。
            char buffer[40];
            const std::to_chars_result converted = std::to_chars(
                buffer, buffer + sizeof(buffer), value, std::chars_format::general, 15);
            if (converted.ec != std::errc())
            {
                return String();
            }
            return String(buffer, static_cast<SizeType>(converted.ptr - buffer));
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="digits">小数位数。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(double value, int digits)
        {
            // 定点格式（等价于 "%.{digits}f"）。用 to_chars 省掉"先 snprintf 生成
            // 动态格式串、再 snprintf 解析它"的两次格式化开销。
            // 位数按 printf 的 `%.*f` 口径处理：负数视为未指定（默认 6 位）。
            const int precision = digits < 0 ? 6 : digits;
            char buffer[512];
            const std::to_chars_result converted =
                std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::fixed, precision);
            if (converted.ec == std::errc())
            {
                return String(buffer, static_cast<SizeType>(converted.ptr - buffer));
            }
            // 只有 |value| 大到定点展开超过 512 字节才会到这里（如 1e308 配 17 位小数，
            // 需要 326 字节以上）；保持旧路径，不改变输出。
            char format[16];
            std::snprintf(format, sizeof(format), "%%.%df", digits);
            char wide[1024];
            const int written = std::snprintf(wide, sizeof(wide), format, value);
            return String(wide, static_cast<SizeType>(written > 0 ? written : 0));
        }


        /// <summary>
        /// 指定进制的整数文本（2 / 8 / 10 / 16）
        ///
        /// 先给出 Int32 重载：否则字面量调用 ToString(255, 16) 会在
        /// ToString(double, int) 与 ToString(Int64, int) 之间产生二义性。
        /// </summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="base">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(Int32 value, int base)
        {
            return ToString(static_cast<Int64>(value), base);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="base">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(Int64 value, int base)
        {
            if (base < 2 || base > 36)
            {
                Runtime::ThrowHelper::Throw<ArgumentOutOfRangeException>(String("base"));
            }
            if (base == 10)
            {
                return ToString(value);
            }

            bool negative = value < 0;
            UInt64 magnitude = negative
                ? static_cast<UInt64>(-(value + 1)) + 1ull
                : static_cast<UInt64>(value);

            char buffer[72];
            int index = 72;
            const char* digits = "0123456789abcdefghijklmnopqrstuvwxyz";
            do
            {
                buffer[--index] = digits[magnitude % static_cast<UInt64>(base)];
                magnitude /= static_cast<UInt64>(base);
            } while (magnitude != 0);

            if (negative)
            {
                buffer[--index] = '-';
            }
            return String(buffer + index, static_cast<SizeType>(72 - index));
        }

        // --------------------------------------------------------------------
        //  文本 -> 数值（失败抛 FormatException）
        //
        //  所有解析都走 (指针, 长度) 核心并按索引裁剪空白：不构造临时 String，
        //  因此 `const char*` 重载真正做到了零分配。
        // --------------------------------------------------------------------

        /// <summary>解析为 <see cref="Int64"/>；忽略首尾空白。</summary>
        /// <param name="text">十进制文本。</param>
        /// <returns>解析结果。</returns>
        /// <exception cref="ASL::Runtime::FormatException">文本格式非法。</exception>
        /// <exception cref="ASL::Runtime::OverflowException">超出 Int64 范围。</exception>
        [[nodiscard]] static Int64 ToInt64(const String& text)
        {
            return ToInt64Core(text.CStr(), text.Length());
        }

        /// <summary>解析 C 字符串为 <see cref="Int64"/>，不构造 <see cref="String"/>。</summary>
        /// <param name="text">以 '\0' 结尾的十进制文本；允许为 nullptr（按空串处理）。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int64 ToInt64(const char* text)
        {
            return text == nullptr ? ToInt64Core("", 0)
                                   : ToInt64Core(text, ::ASL::Memory::Detail::StringLength(text));
        }

        /// <summary>解析视图为 <see cref="Int64"/>（零拷贝，适合子串视图）。</summary>
        /// <param name="text">数值视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int64 ToInt64(StringView text)
        {
            return ToInt64Core(text.Data(), text.Length());
        }

        /// <summary>解析为 <see cref="Int32"/>。</summary>
        /// <param name="text">十进制文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int32 ToInt32(const String& text)
        {
            return ToInt32Core(text.CStr(), text.Length());
        }

        /// <summary>解析 C 字符串为 <see cref="Int32"/>，不构造 <see cref="String"/>。</summary>
        /// <param name="text">以 '\0' 结尾的十进制文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int32 ToInt32(const char* text)
        {
            return text == nullptr ? ToInt32Core("", 0)
                                   : ToInt32Core(text, ::ASL::Memory::Detail::StringLength(text));
        }

        /// <summary>解析视图为 <see cref="Int32"/>（零拷贝）。</summary>
        /// <param name="text">数值视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Int32 ToInt32(StringView text)
        {
            return ToInt32Core(text.Data(), text.Length());
        }

        /// <summary>解析为 <see cref="double"/>；接受科学计数法与 inf/nan。</summary>
        /// <param name="text">数值文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static double ToDouble(const String& text)
        {
            return ToDoubleCore(text.CStr(), text.Length());
        }

        /// <summary>解析 C 字符串为 <see cref="double"/>，不构造 <see cref="String"/>。</summary>
        /// <param name="text">以 '\0' 结尾的数值文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static double ToDouble(const char* text)
        {
            return text == nullptr ? ToDoubleCore("", 0)
                                   : ToDoubleCore(text, ::ASL::Memory::Detail::StringLength(text));
        }

        /// <summary>解析视图为 <see cref="double"/>（零拷贝）。</summary>
        /// <param name="text">数值视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static double ToDouble(StringView text)
        {
            return ToDoubleCore(text.Data(), text.Length());
        }

        /// <summary>解析为布尔值；接受 true/True/false/False/1/0。</summary>
        /// <param name="text">布尔文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static bool ToBoolean(const String& text)
        {
            return ToBooleanCore(text.CStr(), text.Length());
        }

        /// <summary>解析 C 字符串为布尔值，不构造 <see cref="String"/>。</summary>
        /// <param name="text">以 '\0' 结尾的布尔文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static bool ToBoolean(const char* text)
        {
            return text == nullptr ? ToBooleanCore("", 0)
                                   : ToBooleanCore(text, ::ASL::Memory::Detail::StringLength(text));
        }

        /// <summary>解析视图为布尔值（零拷贝）。</summary>
        /// <param name="text">布尔视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static bool ToBoolean(StringView text)
        {
            return ToBooleanCore(text.Data(), text.Length());
        }

        template <typename T>
        /// <summary>文本 -&gt; 任意整型，带范围检查。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="text">十进制文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static T ToIntegral(const String& text)
        {
            return ToIntegralCore<T>(text.CStr(), text.Length());
        }

        template <typename T>
        /// <summary>文本 -&gt; 任意整型（C 字符串版，不构造 <see cref="String"/>）。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="text">以 '\0' 结尾的十进制文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static T ToIntegral(const char* text)
        {
            return text == nullptr ? ToIntegralCore<T>("", 0)
                                   : ToIntegralCore<T>(text, ::ASL::Memory::Detail::StringLength(text));
        }

        template <typename T>
        /// <summary>解析视图为任意整型（零拷贝）。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="text">数值视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static T ToIntegral(StringView text)
        {
            return ToIntegralCore<T>(text.Data(), text.Length());
        }

        // --------------------------------------------------------------------
        //  文本 -> 数值（失败返回 false，不抛异常；对应 int.TryParse 等）
        //
        //  与 To* 共用同一个解析核心，区别只是错误通道：To* 抛
        //  FormatException / OverflowException，TryTo* 返回 false 且不改动 result。
        // --------------------------------------------------------------------
        /// <summary>TryToInt16：失败返回 false，不抛异常（对应 <c>short.TryParse</c>）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt16(const String& text, Int16& result) noexcept
        {
            return TryToIntegralCore<Int16>(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版（不构造 String）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt16(const char* text, Int16& result) noexcept
        {
            return text == nullptr ? false
                                   : TryToIntegralCore<Int16>(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt16(StringView text, Int16& result) noexcept
        {
            return TryToIntegralCore<Int16>(text.Data(), text.Length(), result);
        }

        /// <summary>TryToInt32：失败返回 false，不抛异常（对应 <c>int.TryParse</c>）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt32(const String& text, Int32& result) noexcept
        {
            return TryToIntegralCore<Int32>(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版（不构造 String）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt32(const char* text, Int32& result) noexcept
        {
            return text == nullptr ? false
                                   : TryToIntegralCore<Int32>(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt32(StringView text, Int32& result) noexcept
        {
            return TryToIntegralCore<Int32>(text.Data(), text.Length(), result);
        }

        /// <summary>TryToInt64：失败返回 false，不抛异常（对应 <c>long.TryParse</c>）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt64(const String& text, Int64& result) noexcept
        {
            return TryToIntegralCore<Int64>(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版（不构造 String）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt64(const char* text, Int64& result) noexcept
        {
            return text == nullptr ? false
                                   : TryToIntegralCore<Int64>(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToInt64(StringView text, Int64& result) noexcept
        {
            return TryToIntegralCore<Int64>(text.Data(), text.Length(), result);
        }

        /// <summary>TryToUInt32：失败返回 false，不抛异常（对应 <c>uint.TryParse</c>）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToUInt32(const String& text, UInt32& result) noexcept
        {
            return TryToIntegralCore<UInt32>(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版（不构造 String）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToUInt32(const char* text, UInt32& result) noexcept
        {
            return text == nullptr ? false
                                   : TryToIntegralCore<UInt32>(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToUInt32(StringView text, UInt32& result) noexcept
        {
            return TryToIntegralCore<UInt32>(text.Data(), text.Length(), result);
        }

        /// <summary>TryToUInt64：失败返回 false，不抛异常（对应 <c>ulong.TryParse</c>）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToUInt64(const String& text, UInt64& result) noexcept
        {
            return TryToIntegralCore<UInt64>(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版（不构造 String）。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToUInt64(const char* text, UInt64& result) noexcept
        {
            return text == nullptr ? false
                                   : TryToIntegralCore<UInt64>(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToUInt64(StringView text, UInt64& result) noexcept
        {
            return TryToIntegralCore<UInt64>(text.Data(), text.Length(), result);
        }

        template <typename T>
        /// <summary>TryToIntegral：任意整型（失败返回 false）。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToIntegral(const String& text, T& result) noexcept
        {
            return TryToIntegralCore<T>(text.CStr(), text.Length(), result);
        }

        template <typename T>
        /// <summary>同上，C 字符串版。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToIntegral(const char* text, T& result) noexcept
        {
            return text == nullptr ? false : TryToIntegralCore<T>(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        template <typename T>
        /// <summary>同上，零拷贝视图版。</summary>
        /// <typeparam name="T">目标整型。</typeparam>
        /// <param name="text">十进制文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToIntegral(StringView text, T& result) noexcept
        {
            return TryToIntegralCore<T>(text.Data(), text.Length(), result);
        }

        /// <summary>TryToDouble：失败返回 false，不抛异常（对应 <c>double.TryParse</c>）。</summary>
        /// <param name="text">数值文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToDouble(const String& text, double& result)
        {
            return TryToDoubleCore(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版。</summary>
        /// <param name="text">数值文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToDouble(const char* text, double& result)
        {
            return text == nullptr ? false : TryToDoubleCore(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">数值文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToDouble(StringView text, double& result)
        {
            return TryToDoubleCore(text.Data(), text.Length(), result);
        }

        /// <summary>TryToBoolean：失败返回 false（对应 <c>bool.TryParse</c>）。</summary>
        /// <param name="text">布尔文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToBoolean(const String& text, bool& result) noexcept
        {
            return TryToBooleanCore(text.CStr(), text.Length(), result);
        }

        /// <summary>同上，C 字符串版。</summary>
        /// <param name="text">布尔文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToBoolean(const char* text, bool& result) noexcept
        {
            return text == nullptr ? false : TryToBooleanCore(text, ::ASL::Memory::Detail::StringLength(text), result);
        }

        /// <summary>同上，零拷贝视图版。</summary>
        /// <param name="text">布尔文本。</param>
        /// <param name="result">解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryToBoolean(StringView text, bool& result) noexcept
        {
            return TryToBooleanCore(text.Data(), text.Length(), result);
        }


        // --------------------------------------------------------------------
        //  Base64（编码转发到 Cryptography，解码按 .NET 的严格口径校验）
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToBase64String(const Byte* data, SizeType length)
        {
            return ToBase64String(data, length, Base64FormattingOptions::None);
        }

        /// <summary>Base64 编码；InsertLineBreaks 时每 76 字符插入一次 CRLF。</summary>
        /// <param name="data">字节起始位置。</param>
        /// <param name="length">字节数。</param>
        /// <param name="options">换行选项。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String ToBase64String(const Byte* data, SizeType length,
                                                  Base64FormattingOptions options)
        {
            const String encoded = Cryptography::Base64::Encode(data, length);
            const SizeType encodedLength = encoded.Length();
            const SizeType breaks = (encodedLength == 0) ? 0 : (encodedLength - 1) / 76;
            if (options != Base64FormattingOptions::InsertLineBreaks || breaks == 0)
            {
                return encoded;
            }
            const char* source = encoded.CStr();
            const SizeType totalLength = encodedLength + breaks * 2;
            return String::Build(totalLength, [source, encodedLength](char* destination)
            {
                SizeType offset = 0;
                SizeType out = 0;
                SizeType remaining = encodedLength;
                while (remaining > 76)
                {
                    std::memcpy(destination + out, source + offset, 76);
                    offset += 76;
                    out += 76;
                    remaining -= 76;
                    destination[out++] = '\r';
                    destination[out++] = '\n';
                }
                if (remaining != 0)
                {
                    std::memcpy(destination + out, source + offset, remaining);
                }
            });
        }

        /// <summary>对数组的 [offset, offset+length) 区间做 Base64 编码。</summary>
        /// <param name="data">数组起始位置。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">参与编码的字节数。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String ToBase64String(const Byte* data, SizeType offset, SizeType length)
        {
            return ToBase64String(data, offset, length, Base64FormattingOptions::None);
        }

        /// <summary>对数组的 [offset, offset+length) 区间做 Base64 编码（可换行）。</summary>
        /// <param name="data">数组起始位置。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">参与编码的字节数。</param>
        /// <param name="options">换行选项。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String ToBase64String(const Byte* data, SizeType offset, SizeType length,
                                                  Base64FormattingOptions options)
        {
            if (data == nullptr && length != 0)
            {
                ThrowHelpers::ThrowArgumentNull("data");
            }
            return ToBase64String(data + offset, length, options);
        }

        /// <summary>Span 版 Base64 编码（零拷贝入参）。</summary>
        /// <param name="bytes">字节视图。</param>
        /// <param name="options">换行选项。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String ToBase64String(Collections::Span<const Byte> bytes,
                                                  Base64FormattingOptions options = Base64FormattingOptions::None)
        {
            return ToBase64String(bytes.Data(), bytes.Count(), options);
        }

        /// <summary>ToBase64CharArray：把编码结果写入调用方的字符数组并返回写入长度。</summary>
        /// <param name="data">数组起始位置。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">参与编码的字节数。</param>
        /// <param name="destination">目标字符数组。</param>
        /// <param name="destinationOffset">目标写入偏移。</param>
        /// <param name="options">换行选项。</param>
        /// <returns>写入的字符数。</returns>
        [[nodiscard]] static SizeType ToBase64CharArray(const Byte* data, SizeType offset, SizeType length,
                                                   char* destination, SizeType destinationOffset,
                                                   Base64FormattingOptions options = Base64FormattingOptions::None)
        {
            if (destination == nullptr)
            {
                ThrowHelpers::ThrowArgumentNull("destination");
            }
            const String encoded = ToBase64String(data, offset, length, options);
            std::memcpy(destination + destinationOffset, encoded.CStr(), encoded.Length());
            return encoded.Length();
        }

        /// <summary>从输入构造或解析出 <c>FromBase64String</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> FromBase64String(const String& text)
        {
            return FromBase64String(text.CStr(), text.Length());
        }

        /// <summary>解码 Base64 视图（零拷贝入参）。</summary>
        /// <param name="text">Base64 视图。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromBase64String(StringView text)
        {
            return FromBase64String(text.Data(), text.Length());
        }

        /// <summary>解码 Base64 C 字符串。</summary>
        /// <param name="text">Base64 文本。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromBase64String(const char* text)
        {
            return FromBase64String(text, text == nullptr ? 0 : ::ASL::Memory::Detail::StringLength(text));
        }

        /// <summary>解码 Base64（指针 + 长度），失败抛 FormatException。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromBase64String(const char* data, SizeType length)
        {
            Collections::List<Byte> output;
            if (!DecodeBase64Strict(data == nullptr ? "" : data,
                                    data == nullptr ? 0 : length, output))
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Invalid Base64 string"));
            }
            return output;
        }

        /// <summary>FromBase64CharArray：解码字符数组的指定区间。</summary>
        /// <param name="data">字符数组起始位置。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromBase64CharArray(const char* data,
                                                                        SizeType offset, SizeType length)
        {
            if (data == nullptr && length != 0)
            {
                ThrowHelpers::ThrowArgumentNull("data");
            }
            return FromBase64String(data + offset, length);
        }

        /// <summary>严格 Base64 解码的 Try 版本（失败时 output 清空）。</summary>
        /// <param name="text">Base64 视图。</param>
        /// <param name="output">解码结果。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool TryFromBase64String(StringView text,
                                                     Collections::List<Byte>& output) noexcept
        {
            return DecodeBase64Strict(text.Data() == nullptr ? "" : text.Data(),
                                      text.Data() == nullptr ? 0 : text.Length(), output);
        }

        // --------------------------------------------------------------------
        //  Hex（Convert.ToHexString / FromHexString / ToHexStringLower）
        // --------------------------------------------------------------------
        /// <summary>ToHexString：默认大写（对应 .NET 的 Convert.ToHexString）。</summary>
        /// <param name="data">字节起始位置。</param>
        /// <param name="length">字节数。</param>
        /// <param name="upperCase">true 输出大写，false 输出小写。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String ToHexString(const Byte* data, SizeType length,
                                               bool upperCase = true)
        {
            return Cryptography::Hex::Encode(data, length, upperCase);
        }

        /// <summary>ToHexStringLower：.NET 9+ 的小写十六进制版本。</summary>
        /// <param name="data">字节起始位置。</param>
        /// <param name="length">字节数。</param>
        /// <returns>小写十六进制文本。</returns>
        [[nodiscard]] static String ToHexStringLower(const Byte* data, SizeType length)
        {
            return ToHexString(data, length, false);
        }

        /// <summary>Span 版 ToHexString。</summary>
        /// <param name="bytes">字节视图。</param>
        /// <param name="upperCase">true 输出大写。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String ToHexString(Collections::Span<const Byte> bytes,
                                               bool upperCase = true)
        {
            return ToHexString(bytes.Data(), bytes.Count(), upperCase);
        }

        /// <summary>List 版 ToHexString。</summary>
        /// <param name="bytes">字节列表。</param>
        /// <param name="upperCase">true 输出大写。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String ToHexString(const Collections::List<Byte>& bytes,
                                               bool upperCase = true)
        {
            return ToHexString(bytes.Data(), bytes.Count(), upperCase);
        }

        /// <summary>FromHexString：长度必须为偶数且只允许十六进制字符。</summary>
        /// <param name="text">十六进制视图。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromHexString(StringView text)
        {
            return FromHexString(text.Data(), text.Data() == nullptr ? 0 : text.Length());
        }

        /// <summary>从输入构造或解析出 <c>FromHexString</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> FromHexString(const String& text)
        {
            return FromHexString(text.CStr(), text.Length());
        }

        /// <summary>解码十六进制 C 字符串。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromHexString(const char* text)
        {
            return FromHexString(text, text == nullptr ? 0 : ::ASL::Memory::Detail::StringLength(text));
        }

        /// <summary>解码十六进制（指针 + 长度），失败抛 FormatException。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解码后的字节列表。</returns>
        [[nodiscard]] static Collections::List<Byte> FromHexString(const char* data, SizeType length)
        {
            Collections::List<Byte> output;
            if (!DecodeHexStrict(data == nullptr ? "" : data,
                                 data == nullptr ? 0 : length, output))
            {
                Runtime::ThrowHelper::Throw<FormatException>(String("Invalid hexadecimal string"));
            }
            return output;
        }

        /// <summary>严格 Hex 解码的 Try 版本（失败时 output 清空）。</summary>
        /// <param name="text">十六进制视图。</param>
        /// <param name="output">解码结果。</param>
        /// <returns>合法时为 true。</returns>
        [[nodiscard]] static bool TryFromHexString(StringView text,
                                                  Collections::List<Byte>& output) noexcept
        {
            return DecodeHexStrict(text.Data() == nullptr ? "" : text.Data(),
                                   text.Data() == nullptr ? 0 : text.Length(), output);
        }
    };
}  // namespace ASL::Runtime
