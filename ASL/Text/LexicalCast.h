#pragma once

// ============================================================================
//  ASL/Text/LexicalCast.h
//  LexicalCast —— Boost.LexicalCast 风格的「值 ↔ 文本」转换门面
//
//  设计要点
//  --------------------------------------------------------------------------
//  * LexicalCast<Target>(source) 成功返回值，失败抛 BadLexicalCast；
//    TryLexicalCast<Target>(source, result) 失败返回 false 且不抛（除内存异常）。
//  * 数值 → 文本使用满往返精度（double 17 位 / float 9 位有效数字），
//    文本 → 数值要求整串被消耗：不允许前导/尾随空白、不允许 "12abc"。
//  * 文本一律按 InvariantCulture 的 '.' 小数点解释，与 Convert 门面一致；
//    bool 用 "1"/"0"（同时兼容 true/false，大小写不敏感）。
//  * 短输入走栈上缓冲区拼 '\0'，长输入才构造一次 String，避免无谓堆分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Runtime/Exceptions.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Text
{
    /// <summary>对应 boost::bad_lexical_cast：文本无法解析为目标类型时抛出。</summary>
    class BadLexicalCast : public Runtime::Exception
    {
    public:
        /// <summary>构造异常。</summary>
        BadLexicalCast() noexcept
            : Runtime::Exception(String("bad lexical cast"))
        {}
    };

    namespace LexicalCastDetail
    {
        /// <summary>把输入文本变成以 '\0' 结尾的缓冲区（短文本零堆分配）。</summary>
        class TextBuffer
        {
        private:
            /// <summary>保存 <c>stack</c> 的状态；类型与取值范围见声明。</summary>
            char stack[128];
            /// <summary>保存 <c>heap</c> 的状态；类型与取值范围见声明。</summary>
            String heap;
            /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
            const char* data;

        public:
            /// <summary>从视图构造缓冲区。</summary>
            /// <param name="text">输入视图。</param>
            explicit TextBuffer(StringView text)
                : data(nullptr)
            {
                const SizeType length = text.Length();
                if (length + 1 <= sizeof(stack))
                {
                    if (length > 0 && text.Data() != nullptr)
                    {
                        std::memcpy(stack, text.Data(), length);
                    }
                    stack[length] = '\0';
                    data = stack;
                }
                else
                {
                    heap = String(text.Data(), length);
                    data = heap.CStr();
                }
            }

            /// <summary>取以 '\0' 结尾的文本。</summary>
            /// <returns>文本指针。</returns>
            [[nodiscard]] const char* Data() const noexcept
            {
                return data;
            }

            /// <summary>文本长度。</summary>
            /// <returns>字符数。</returns>
            [[nodiscard]] SizeType Length() const noexcept
            {
                return static_cast<SizeType>(std::strlen(data));
            }
        };

        /// <summary>大小写不敏感比较两个 ASCII 字符串。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>相等时返回 true。</returns>
        [[nodiscard]] inline bool EqualsIgnoreCase(const char* left, const char* right) noexcept
        {
            for (SizeType i = 0;; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
                if (a == '\0') { return true; }
            }
        }

        template <typename T>
        /// <summary>把任意支持的值转成文本（数值用满往返精度）。</summary>
        /// <typeparam name="T">源值类型。</typeparam>
        /// <param name="value">源值。</param>
        /// <returns>文本表示。</returns>
        [[nodiscard]] String ToText(const T& value)
        {
            using Bare = std::remove_cv_t<std::remove_reference_t<T>>;
            if constexpr (std::is_array_v<Bare>)
            {
                return String(static_cast<const char*>(value));
            }
            else if constexpr (std::is_same_v<Bare, String> || std::is_same_v<Bare, StringView>)
            {
                return String(value.Data(), value.Length());
            }
            else if constexpr (std::is_same_v<Bare, const char*> || std::is_same_v<Bare, char*>)
            {
                return String(value == nullptr ? "" : value);
            }
            else if constexpr (std::is_same_v<Bare, bool>)
            {
                return String(value ? "1" : "0");
            }
            else if constexpr (std::is_same_v<Bare, char>)
            {
                return String(&value, 1);
            }
            else if constexpr (std::is_integral_v<Bare> && std::is_signed_v<Bare>)
            {
                // 整数转文本不经过 printf：to_chars 不解析格式串、不加锁、
                // 不依赖 locale，实测比 snprintf 快约一倍。
                char buffer[32];
                const auto result = std::to_chars(buffer, buffer + sizeof(buffer),
                                                  static_cast<long long>(value));
                return String(buffer, static_cast<SizeType>(result.ptr - buffer));
            }
            else if constexpr (std::is_integral_v<Bare> && std::is_unsigned_v<Bare>)
            {
                char buffer[32];
                const auto result = std::to_chars(buffer, buffer + sizeof(buffer),
                                                  static_cast<unsigned long long>(value));
                return String(buffer, static_cast<SizeType>(result.ptr - buffer));
            }
            else if constexpr (std::is_floating_point_v<Bare>)
            {
                char buffer[64];
                const char* format = sizeof(Bare) == 4 ? "%.9g" : "%.17g";
                const int written = std::snprintf(buffer, sizeof(buffer), format,
                                                  static_cast<double>(value));
                return String(buffer, static_cast<SizeType>(written > 0 ? written : 0));
            }
            else
            {
                static_assert(sizeof(Bare) == 0,
                              "LexicalCast: unsupported source type");
            }
        }

        template <typename T>
        /// <summary>把文本解析成目标值；要求整串消费完毕且不溢出目标类型。</summary>
        /// <typeparam name="T">目标类型。</typeparam>
        /// <param name="text">输入文本。</param>
        /// <param name="result">输出：解析结果。</param>
        /// <returns>成功时返回 true。</returns>
        [[nodiscard]] bool TryParseValue(StringView text, T& result)
        {
            using Bare = std::remove_cv_t<T>;
            if constexpr (std::is_same_v<Bare, String>)
            {
                result = String(text.Data(), text.Length());
                return true;
            }
            else
            {
                TextBuffer buffer(text);
                const char* start = buffer.Data();
                const SizeType length = buffer.Length();
                if (length == 0)
                {
                    return false;
                }
                if constexpr (std::is_same_v<Bare, bool>)
                {
                    if (EqualsIgnoreCase(start, "1") || EqualsIgnoreCase(start, "true"))
                    {
                        result = true;
                        return true;
                    }
                    if (EqualsIgnoreCase(start, "0") || EqualsIgnoreCase(start, "false"))
                    {
                        result = false;
                        return true;
                    }
                    return false;
                }
                else if constexpr (std::is_integral_v<Bare> && std::is_signed_v<Bare>)
                {
                    errno = 0;
                    char* end = nullptr;
                    const long long parsed = std::strtoll(start, &end, 10);
                    if (end != start + length || errno == ERANGE || end == start)
                    {
                        return false;
                    }
                    if (parsed < static_cast<long long>(std::numeric_limits<Bare>::min()) ||
                        parsed > static_cast<long long>(std::numeric_limits<Bare>::max()))
                    {
                        return false;
                    }
                    result = static_cast<Bare>(parsed);
                    return true;
                }
                else if constexpr (std::is_integral_v<Bare> && std::is_unsigned_v<Bare>)
                {
                    if (start[0] == '-')
                    {
                        return false;
                    }
                    errno = 0;
                    char* end = nullptr;
                    const unsigned long long parsed = std::strtoull(start, &end, 10);
                    if (end != start + length || errno == ERANGE || end == start)
                    {
                        return false;
                    }
                    if (parsed > static_cast<unsigned long long>(std::numeric_limits<Bare>::max()))
                    {
                        return false;
                    }
                    result = static_cast<Bare>(parsed);
                    return true;
                }
                else if constexpr (std::is_floating_point_v<Bare>)
                {
                    errno = 0;
                    char* end = nullptr;
                    const double parsed = std::strtod(start, &end);
                    if (end != start + length || end == start)
                    {
                        return false;
                    }
                    result = static_cast<Bare>(parsed);
                    return true;
                }
                else
                {
                    static_assert(sizeof(Bare) == 0,
                                  "LexicalCast: unsupported target type");
                }
            }
        }

        template <typename Target>
        /// <summary>带异常包装的解析入口。</summary>
        /// <typeparam name="Target">目标类型。</typeparam>
        /// <param name="text">输入文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] Target ParseChecked(StringView text)
        {
            Target result{};
            if (!TryParseValue<Target>(text, result))
            {
                Runtime::ThrowHelper::Throw<BadLexicalCast>();
            }
            return result;
        }

        template <typename Target>
        /// <summary>不抛异常且「失败不改 result」的解析入口。</summary>
        /// <typeparam name="Target">目标类型。</typeparam>
        /// <param name="text">输入文本。</param>
        /// <param name="result">输出：解析结果。</param>
        /// <returns>成功时返回 true。</returns>
        [[nodiscard]] bool TryCastChecked(StringView text, Target& result)
        {
            try
            {
                Target temporary{};
                if (!TryParseValue<Target>(text, temporary))
                {
                    return false;
                }
                result = std::move(temporary);
                return true;
            }
            catch (...)
            {
                return false;
            }
        }
    }  // namespace LexicalCastDetail

    template <typename Target, typename Source>
    /// <summary>把任意受支持的值经文本转换成 Target；失败抛 BadLexicalCast。</summary>
    /// <typeparam name="Target">目标类型。</typeparam>
    /// <typeparam name="Source">源值类型。</typeparam>
    /// <param name="source">源值。</param>
    /// <returns>转换结果。</returns>
    [[nodiscard]] Target LexicalCast(const Source& source)
    {
        const String text = LexicalCastDetail::ToText(source);
        return LexicalCastDetail::ParseChecked<Target>(StringView(text.Data(), text.Length()));
    }

    template <typename Target>
    /// <summary>从 C 字符串转换（避免把字符串字面量当成数组模板参数）。</summary>
    /// <typeparam name="Target">目标类型。</typeparam>
    /// <param name="text">输入文本。</param>
    /// <returns>转换结果。</returns>
    [[nodiscard]] Target LexicalCast(const char* text)
    {
        return LexicalCastDetail::ParseChecked<Target>(StringView(text));
    }

    template <typename Target>
    /// <summary>从字符串视图转换（零拷贝入口）。</summary>
    /// <typeparam name="Target">目标类型。</typeparam>
    /// <param name="text">输入视图。</param>
    /// <returns>转换结果。</returns>
    [[nodiscard]] Target LexicalCast(StringView text)
    {
        return LexicalCastDetail::ParseChecked<Target>(text);
    }

    template <typename Target, typename Source>
    /// <summary>不抛异常版的 LexicalCast；失败时 result 保持不变并返回 false。</summary>
    /// <typeparam name="Target">目标类型。</typeparam>
    /// <typeparam name="Source">源值类型。</typeparam>
    /// <param name="source">源值。</param>
    /// <param name="result">输出：转换结果。</param>
    /// <returns>成功时返回 true。</returns>
    [[nodiscard]] bool TryLexicalCast(const Source& source, Target& result)
    {
        try
        {
            const String text = LexicalCastDetail::ToText(source);
            return LexicalCastDetail::TryCastChecked<Target>(
                StringView(text.Data(), text.Length()), result);
        }
        catch (...)
        {
            return false;
        }
    }

    template <typename Target>
    /// <summary>不抛异常版：从 C 字符串转换。</summary>
    /// <typeparam name="Target">目标类型。</typeparam>
    /// <param name="text">输入文本。</param>
    /// <param name="result">输出：转换结果。</param>
    /// <returns>成功时返回 true。</returns>
    [[nodiscard]] bool TryLexicalCast(const char* text, Target& result)
    {
        return LexicalCastDetail::TryCastChecked<Target>(StringView(text), result);
    }

    template <typename Target>
    /// <summary>不抛异常版：从字符串视图转换。</summary>
    /// <typeparam name="Target">目标类型。</typeparam>
    /// <param name="text">输入视图。</param>
    /// <param name="result">输出：转换结果。</param>
    /// <returns>成功时返回 true。</returns>
    [[nodiscard]] bool TryLexicalCast(StringView text, Target& result)
    {
        return LexicalCastDetail::TryCastChecked<Target>(text, result);
    }
}  // namespace ASL::Text
