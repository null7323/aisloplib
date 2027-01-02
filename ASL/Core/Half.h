#pragma once

// ============================================================================
//  ASL/Core/Half.h
//  Half —— 对应 System.Half（IEEE 754 binary16，.NET 5 起）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 存储就是一个 UInt16 位模式，与 .NET 的 Half 完全一致；与 Float32 之间
//     的转换按 IEEE 754 的 round-to-nearest-even 实现（向量化/硬件指令可用，
//     这里用纯整数位运算，保证可移植）。
//  2. 与 .NET 一样提供隐式双向转换：Half → float、float → Half 都可以直接赋值。
//  3. 常量（MaxValue / Epsilon / NaN …）与 .NET 同名同值。
// ============================================================================

#include "Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ASL
{
    /// <summary>类型 <c>Half</c>：职责与用法见下列公开成员。</summary>
    class Half
    {
    private:
        /// <summary>保存 <c>bits</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 bits;

        constexpr explicit Half(UInt16 rawBits, bool /*tag*/) noexcept
            : bits(rawBits)
        {}

    public:
        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Half</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Half() noexcept
            : bits(0)
        {}

        /// <summary>float → Half（隐式，对应 .NET 的 implicit operator Half(float)）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Half(Float32 value) noexcept
            : bits(FloatToBits(value))
        {}

        /// <summary>double → Half（显式，避免意外的精度损失）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Half(Float64 value) noexcept
            : bits(FloatToBits(static_cast<Float32>(value)))
        {}

        /// <summary>由原始位模式构造（对应 BitConverter.UInt16BitsToHalf）</summary>
        /// <param name="rawBits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Half FromBits(UInt16 rawBits) noexcept
        {
            return Half(rawBits, true);
        }

        /// <summary>取出原始位模式（对应 BitConverter.HalfToUInt16Bits）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr UInt16 GetBits() const noexcept
        {
            return bits;
        }

        // --------------------------------------------------------------------
        // 转换
        // --------------------------------------------------------------------
        /// <summary>提供 <c>ToSingle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Float32 ToSingle() const noexcept
        {
            return BitsToFloat(bits);
        }

        /// <summary>Half → float（隐式，对应 .NET 的 implicit operator float(Half)）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        operator Float32() const noexcept
        {
            return BitsToFloat(bits);
        }

        /// <summary>Half → double（显式）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        explicit operator Float64() const noexcept
        {
            return static_cast<Float64>(BitsToFloat(bits));
        }

        // --------------------------------------------------------------------
        // 常量
        // --------------------------------------------------------------------
        /// <summary>保存 <c>MaxValue</c> 的状态；类型与取值范围见声明。</summary>
        static const Half MaxValue;
        /// <summary>保存 <c>MinValue</c> 的状态；类型与取值范围见声明。</summary>
        static const Half MinValue;
        /// <summary>保存 <c>Epsilon</c> 的状态；类型与取值范围见声明。</summary>
        static const Half Epsilon;
        /// <summary>保存 <c>PositiveInfinity</c> 的状态；类型与取值范围见声明。</summary>
        static const Half PositiveInfinity;
        /// <summary>保存 <c>NegativeInfinity</c> 的状态；类型与取值范围见声明。</summary>
        static const Half NegativeInfinity;
        /// <summary>保存 <c>NaN</c> 的状态；类型与取值范围见声明。</summary>
        static const Half NaN;
        /// <summary>保存 <c>Zero</c> 的状态；类型与取值范围见声明。</summary>
        static const Half Zero;
        /// <summary>保存 <c>NegativeZero</c> 的状态；类型与取值范围见声明。</summary>
        static const Half NegativeZero;

        // --------------------------------------------------------------------
        // 分类（与 System.Half 的静态方法同名）
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsNaN</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsNaN(Half value) noexcept
        {
            return (value.bits & 0x7C00) == 0x7C00 && (value.bits & 0x03FF) != 0;
        }

        /// <summary>判断 <c>IsInfinity</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsInfinity(Half value) noexcept
        {
            return (value.bits & 0x7FFF) == 0x7C00;
        }

        /// <summary>判断 <c>IsPositiveInfinity</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsPositiveInfinity(Half value) noexcept
        {
            return value.bits == 0x7C00;
        }

        /// <summary>判断 <c>IsNegativeInfinity</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsNegativeInfinity(Half value) noexcept
        {
            return value.bits == 0xFC00;
        }

        /// <summary>判断 <c>IsFinite</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsFinite(Half value) noexcept
        {
            return (value.bits & 0x7C00) != 0x7C00;
        }

        /// <summary>判断 <c>IsNegative</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsNegative(Half value) noexcept
        {
            return (value.bits & 0x8000) != 0 && !IsNaN(value);
        }

        /// <summary>判断 <c>IsNormal</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsNormal(Half value) noexcept
        {
            UInt16 exponent = static_cast<UInt16>(value.bits & 0x7C00);
            return exponent != 0 && exponent != 0x7C00;
        }

        /// <summary>判断 <c>IsSubnormal</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsSubnormal(Half value) noexcept
        {
            return (value.bits & 0x7C00) == 0 && (value.bits & 0x03FF) != 0;
        }

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>提供 <c>CompareTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 CompareTo(Half other) const noexcept
        {
            Float32 left = ToSingle();
            Float32 right = other.ToSingle();
            if (left < right)
            {
                return -1;
            }
            if (left > right)
            {
                return 1;
            }
            if (left == right)
            {
                return 0;
            }
            // 至少一边是 NaN
            if (IsNaN(*this))
            {
                return IsNaN(other) ? 0 : -1;
            }
            return 1;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(Half other) const noexcept
        {
            // .NET 的 Half.Equals 把 NaN 视作等于 NaN，且区分 +0 / -0
            return bits == other.bits || (IsNaN(*this) && IsNaN(other));
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            if (IsNaN(*this))
            {
                return static_cast<SizeType>(0x7E00u);
            }
            if (bits == 0x8000)
            {
                return 0;   // +0 与 -0 必须同哈希
            }
            return static_cast<SizeType>(bits);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(Half other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(Half other) const noexcept { return !Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(Half other) const noexcept { return CompareTo(other) < 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(Half other) const noexcept { return CompareTo(other) > 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(Half other) const noexcept { return CompareTo(other) <= 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(Half other) const noexcept { return CompareTo(other) >= 0; }

        // --------------------------------------------------------------------
        // 算术（与 .NET 7 起提供的运算符一致）
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Half operator+(Half other) const noexcept { return Half(ToSingle() + other.ToSingle()); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Half operator-(Half other) const noexcept { return Half(ToSingle() - other.ToSingle()); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Half operator*(Half other) const noexcept { return Half(ToSingle() * other.ToSingle()); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Half operator/(Half other) const noexcept { return Half(ToSingle() / other.ToSingle()); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Half operator%(Half other) const noexcept { return Half(std::fmod(ToSingle(), other.ToSingle())); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Half operator-() const noexcept { return FromBits(static_cast<UInt16>(bits ^ 0x8000)); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Half& operator+=(Half other) noexcept { *this = *this + other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Half& operator-=(Half other) noexcept { *this = *this - other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Half& operator*=(Half other) noexcept { *this = *this * other; return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Half& operator/=(Half other) noexcept { *this = *this / other; return *this; }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Half& operator++() noexcept { *this = *this + Half(1.0f); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Half& operator--() noexcept { *this = *this - Half(1.0f); return *this; }

        // --------------------------------------------------------------------
        // 文本
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (IsNaN(*this))
            {
                return String("NaN");
            }
            if (IsPositiveInfinity(*this))
            {
                return String("Infinity");
            }
            if (IsNegativeInfinity(*this))
            {
                return String("-Infinity");
            }

            // 找出能精确回读的最短表示（与 .NET 的"最短往返"输出思路一致）
            Float32 value = ToSingle();
            char buffer[40];
            for (int precision = 1; precision <= 9; ++precision)
            {
                std::snprintf(buffer, sizeof(buffer), "%.*g", precision, static_cast<double>(value));
                char* end = nullptr;
                Float32 parsed = std::strtof(buffer, &end);
                if (end != buffer && Half(parsed).GetBits() == bits)
                {
                    break;
                }
            }
            return String(buffer);
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Half Parse(const String& text)
        {
            Half result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析浮点文本（C 字符串版，不构造 <see cref="String"/>）。</summary>
        /// <param name="text">以 '\0' 结尾的文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Half Parse(const char* text)
        {
            Half result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParse(const String& text, Half& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析浮点文本（C 字符串版，不构造 <see cref="String"/>）。</summary>
        /// <param name="text">以 '\0' 结尾的文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* text, Half& result)
        {
            return text == nullptr ? false : TryParse(text, std::strlen(text), result);
        }

        /// <summary>解析浮点文本的视图版（零拷贝）。</summary>
        /// <param name="text">文本视图。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Half& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>
        /// 指针 + 长度核心：按索引裁剪空白后直接交给 <c>strtof</c>。
        /// </summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 旧实现先 <c>Trim()</c>（首尾有空白时复制整串）再和三个
        /// <c>String("NaN")</c> 之类的临时串比较，一次调用最多四次分配。
        /// </remarks>
        [[nodiscard]] static bool TryParse(const char* data, SizeType length, Half& result)
        {
            if (data == nullptr)
            {
                return false;
            }
            SizeType begin = 0;
            SizeType end = length;
            while (begin < end && IsParseSpace(data[begin])) { ++begin; }
            while (end > begin && IsParseSpace(data[end - 1])) { --end; }
            if (begin == end)
            {
                return false;
            }

            const char* start = data + begin;
            const SizeType count = end - begin;
            if (MatchesToken(start, count, "NaN"))
            {
                result = NaN;
                return true;
            }
            if (MatchesToken(start, count, "Infinity"))
            {
                result = PositiveInfinity;
                return true;
            }
            if (MatchesToken(start, count, "-Infinity"))
            {
                result = NegativeInfinity;
                return true;
            }

            char* stop = nullptr;
            // strtof 比 .NET 宽：能读十六进制浮点（0x10）和简写无穷（inf），
            // 这两种 .NET 都判失败，先挡掉，避免"看起来解析成功"。
            SizeType probe = 0;
            if (start[probe] == '+' || start[probe] == '-') { ++probe; }
            if (probe < count)
            {
                const char first = start[probe];
                if (first == '0' && probe + 1 < count && (start[probe + 1] == 'x' || start[probe + 1] == 'X'))
                {
                    return false;
                }
                if ((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z'))
                {
                    return false;   // NaN / Infinity 已在上面按精确拼写处理过
                }
            }
            // strtof 只认 '\0' 结尾：直接对视图调用会读过界（"12" 的前 1 个字符
            // 会被读成 12，然后因为 stop 越过裁剪区而被判成"解析失败"）。
            // 先搬到 NUL 结尾的临时缓冲，短串走栈、长串才分配。
            char stackBuffer[64];
            String heapBuffer;
            const char* parseTarget = stackBuffer;
            if (count < sizeof(stackBuffer))
            {
                std::memcpy(static_cast<void*>(stackBuffer),
                            static_cast<const void*>(start),
                            count);
                stackBuffer[count] = '\0';
            }
            else
            {
                heapBuffer = String(start, count);
                parseTarget = heapBuffer.CStr();
            }

            const Float32 value = std::strtof(parseTarget, &stop);
            if (stop == parseTarget)
            {
                return false;
            }
            // 必须吃满整段（尾部空白已在上面裁掉）
            if (*stop != '\0')
            {
                return false;
            }
            result = Half(value);
            return true;
        }

    private:
        /// <summary>解析时视为空白的字符（与 String::Trim 的口径一致）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是空白时为 true。</returns>
        [[nodiscard]] static bool IsParseSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n'
                || value == '\v' || value == '\f';
        }

        /// <summary>整段与字面量逐字符比较（区分大小写，不构造临时串）。</summary>
        /// <param name="data">起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="literal">要比较的字面量。</param>
        /// <returns>完全相等时为 true。</returns>
        [[nodiscard]] static bool MatchesToken(const char* data, SizeType length,
                                               const char* literal) noexcept
        {
            SizeType index = 0;
            while (index < length && literal[index] != '\0')
            {
                if (data[index] != literal[index]) { return false; }
                ++index;
            }
            return index == length && literal[index] == '\0';
        }

        // --------------------------------------------------------------------
        // 位级转换
        // --------------------------------------------------------------------
        /// <summary>提供 <c>FloatToBits</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 FloatToBits(Float32 value) noexcept
        {
            UInt32 raw = 0;
            std::memcpy(&raw, &value, sizeof(raw));

            const UInt32 sign = (raw >> 16) & 0x8000u;
            const UInt32 rawExponent = (raw >> 23) & 0xFFu;
            const UInt32 mantissa = raw & 0x7FFFFFu;

            if (rawExponent == 0xFFu)
            {
                // Inf / NaN
                return static_cast<UInt16>(sign | (mantissa != 0 ? 0x7E00u : 0x7C00u));
            }

            Int32 exponent = static_cast<Int32>(rawExponent) - 127 + 15;
            if (exponent >= 0x1F)
            {
                return static_cast<UInt16>(sign | 0x7C00u);   // 上溢 → Inf
            }
            if (exponent <= 0)
            {
                // 次正规数或下溢
                if (exponent < -10)
                {
                    return static_cast<UInt16>(sign);
                }
                UInt32 extended = mantissa | 0x800000u;
                UInt32 shift = static_cast<UInt32>(14 - exponent);
                UInt32 result = extended >> shift;
                UInt32 remainder = extended & ((1u << shift) - 1u);
                UInt32 halfway = 1u << (shift - 1u);
                if (remainder > halfway || (remainder == halfway && (result & 1u) != 0))
                {
                    ++result;
                }
                return static_cast<UInt16>(sign | result);
            }

            UInt32 half = (static_cast<UInt32>(exponent) << 10) | (mantissa >> 13);
            UInt32 remainder = mantissa & 0x1FFFu;
            if (remainder > 0x1000u || (remainder == 0x1000u && (half & 1u) != 0))
            {
                ++half;   // 进位自然会把指数顶上去（65520 → Inf）
            }
            return static_cast<UInt16>(sign | half);
        }

        /// <summary>提供 <c>BitsToFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 BitsToFloat(UInt16 value) noexcept
        {
            const UInt32 sign = (static_cast<UInt32>(value) & 0x8000u) << 16;
            UInt32 exponent = (static_cast<UInt32>(value) >> 10) & 0x1Fu;
            UInt32 mantissa = static_cast<UInt32>(value) & 0x03FFu;

            UInt32 raw = 0;
            if (exponent == 0)
            {
                if (mantissa == 0)
                {
                    raw = sign;
                }
                else
                {
                    // 次正规数 → 规格化
                    Int32 adjusted = 127 - 15 + 1;
                    while ((mantissa & 0x0400u) == 0)
                    {
                        mantissa <<= 1;
                        --adjusted;
                    }
                    mantissa &= 0x03FFu;
                    raw = sign | (static_cast<UInt32>(adjusted) << 23) | (mantissa << 13);
                }
            }
            else if (exponent == 0x1Fu)
            {
                raw = sign | 0x7F800000u | (mantissa << 13);
            }
            else
            {
                raw = sign | ((exponent + 127 - 15) << 23) | (mantissa << 13);
            }

            Float32 result = 0.0f;
            std::memcpy(&result, &raw, sizeof(result));
            return result;
        }
    };

    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="x7BFF">输入参数 <c>x7BFF</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::MaxValue = Half::FromBits(0x7BFF);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="xFBFF">输入参数 <c>xFBFF</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::MinValue = Half::FromBits(0xFBFF);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="x0001">输入参数 <c>x0001</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::Epsilon = Half::FromBits(0x0001);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="x7C00">输入参数 <c>x7C00</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::PositiveInfinity = Half::FromBits(0x7C00);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="xFC00">输入参数 <c>xFC00</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::NegativeInfinity = Half::FromBits(0xFC00);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="x7E00">输入参数 <c>x7E00</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::NaN = Half::FromBits(0x7E00);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="x0000">输入参数 <c>x0000</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::Zero = Half::FromBits(0x0000);
    /// <summary>函数 <c>FromBits</c>：按参数完成对应操作。</summary>
    /// <param name="x8000">输入参数 <c>x8000</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Half Half::NegativeZero = Half::FromBits(0x8000);
}  // namespace ASL
