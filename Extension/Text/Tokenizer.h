#pragma once

// ============================================================================
//  Extension/Text/Tokenizer.h
//  严格 UTF-8、零拷贝文本 token 扫描
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <type_traits>
#include <utility>

namespace ASL::Text
{
    /// <summary>词法单元种类。</summary>
    enum class TokenKind : UInt8
    {
        /// <summary>连续的字母/数字单词。</summary>
        Word,
        /// <summary>数字（含小数与指数）。</summary>
        Number,
        /// <summary>连续空白。</summary>
        Whitespace,
        /// <summary>标点符号。</summary>
        Punctuation,
        /// <summary>表情符号序列。</summary>
        Emoji,
        /// <summary>连续 CJK 字符。</summary>
        CjkRun,
        /// <summary>其它未分类字符。</summary>
        Other
    };

    /// <summary>一个词法单元。</summary>
    struct Token
    {
        /// <summary>单元种类。</summary>
        TokenKind Kind = TokenKind::Other;
        /// <summary>单元文本（指向输入，不拥有内存）。</summary>
        StringView Text;
        /// <summary>相对输入起始的字节偏移。</summary>
        SizeType Offset = 0;
        /// <summary>字节长度。</summary>
        SizeType Length = 0;

        /// <summary>判断本单元是否为指定种类。</summary>
        [[nodiscard]] constexpr bool Is(TokenKind kind) const noexcept
        {
            return Kind == kind;
        }
    };

    namespace TokenizerDetail
    {
        /// <summary>UTF-8 解码结果。</summary>
        struct Decoded
        {
            /// <summary>解码得到的码点。</summary>
            UInt32 CodePoint = 0;
            /// <summary>消耗的字节数。</summary>
            SizeType Length = 1;
            /// <summary>是否解码成功。</summary>
            bool Valid = false;
        };

        /// <summary>判断字节是否为 UTF-8 续字节。</summary>
        [[nodiscard]] inline bool IsContinuation(Byte value) noexcept
        {
            return (value & 0xC0u) == 0x80u;
        }

        /// <summary>从 offset 处解码一个码点；非法序列返回 Valid=false。</summary>
        [[nodiscard]] inline Decoded Decode(const char* data, SizeType length,
                                            SizeType offset) noexcept
        {
            const Byte first = static_cast<Byte>(static_cast<unsigned char>(data[offset]));
            if (first <= 0x7Fu)
            {
                return {static_cast<UInt32>(first), 1, true};
            }
            if (first >= 0xC2u && first <= 0xDFu)
            {
                if (offset + 1 >= length ||
                    !IsContinuation(static_cast<Byte>(static_cast<unsigned char>(data[offset + 1]))))
                {
                    return {};
                }
                const UInt32 value = (static_cast<UInt32>(first & 0x1Fu) << 6) |
                                     static_cast<UInt32>(static_cast<unsigned char>(data[offset + 1]) & 0x3Fu);
                return {value, 2, true};
            }
            if (first >= 0xE0u && first <= 0xEFu)
            {
                if (offset + 2 >= length)
                {
                    return {};
                }
                const Byte second = static_cast<Byte>(static_cast<unsigned char>(data[offset + 1]));
                const Byte third = static_cast<Byte>(static_cast<unsigned char>(data[offset + 2]));
                const bool secondValid = IsContinuation(second) &&
                    (first != 0xE0u || second >= 0xA0u) &&
                    (first != 0xEDu || second <= 0x9Fu);
                if (!secondValid || !IsContinuation(third))
                {
                    return {};
                }
                const UInt32 value = (static_cast<UInt32>(first & 0x0Fu) << 12) |
                                     (static_cast<UInt32>(second & 0x3Fu) << 6) |
                                     static_cast<UInt32>(third & 0x3Fu);
                return {value, 3, true};
            }
            if (first >= 0xF0u && first <= 0xF4u)
            {
                if (offset + 3 >= length)
                {
                    return {};
                }
                const Byte second = static_cast<Byte>(static_cast<unsigned char>(data[offset + 1]));
                const Byte third = static_cast<Byte>(static_cast<unsigned char>(data[offset + 2]));
                const Byte fourth = static_cast<Byte>(static_cast<unsigned char>(data[offset + 3]));
                const bool secondValid = IsContinuation(second) &&
                    (first != 0xF0u || second >= 0x90u) &&
                    (first != 0xF4u || second <= 0x8Fu);
                if (!secondValid || !IsContinuation(third) || !IsContinuation(fourth))
                {
                    return {};
                }
                const UInt32 value = (static_cast<UInt32>(first & 0x07u) << 18) |
                                     (static_cast<UInt32>(second & 0x3Fu) << 12) |
                                     (static_cast<UInt32>(third & 0x3Fu) << 6) |
                                     static_cast<UInt32>(fourth & 0x3Fu);
                return {value, 4, true};
            }
            return {};
        }

        /// <summary>判断码点是否为组合附加符号。</summary>
        [[nodiscard]] inline bool IsCombiningMark(UInt32 value) noexcept
        {
            return (value >= 0x0300u && value <= 0x036Fu) ||
                   (value >= 0x1AB0u && value <= 0x1AFFu) ||
                   (value >= 0x1DC0u && value <= 0x1DFFu) ||
                   (value >= 0x20D0u && value <= 0x20FFu) ||
                   (value >= 0xFE20u && value <= 0xFE2Fu) ||
                   (value >= 0xFE00u && value <= 0xFE0Fu) ||
                   (value >= 0xE0100u && value <= 0xE01EFu);
        }

        /// <summary>判断码点是否为表情肤色修饰符。</summary>
        [[nodiscard]] inline bool IsEmojiModifier(UInt32 value) noexcept
        {
            return value >= 0x1F3FBu && value <= 0x1F3FFu;
        }

        /// <summary>判断码点是否为 CJK 字符。</summary>
        [[nodiscard]] inline bool IsCjk(UInt32 value) noexcept
        {
            return (value >= 0x3400u && value <= 0x4DBFu) ||
                   (value >= 0x4E00u && value <= 0x9FFFu) ||
                   (value >= 0xF900u && value <= 0xFAFFu) ||
                   (value >= 0x20000u && value <= 0x323AFu) ||
                   (value >= 0x3040u && value <= 0x30FFu) ||
                   (value >= 0x31A0u && value <= 0x31BFu) ||
                   (value >= 0xAC00u && value <= 0xD7AFu);
        }

        /// <summary>判断码点是否为可带修饰符的表情基字符。</summary>
        [[nodiscard]] inline bool IsEmojiBase(UInt32 value) noexcept
        {
            return (value >= 0x1F000u && value <= 0x1FAFFu) ||
                   (value >= 0x2600u && value <= 0x27BFu) ||
                   (value >= 0x2300u && value <= 0x23FFu);
        }

        /// <summary>判断码点是否为区域指示符（国旗字母）。</summary>
        [[nodiscard]] inline bool IsRegionalIndicator(UInt32 value) noexcept
        {
            return value >= 0x1F1E6u && value <= 0x1F1FFu;
        }

        /// <summary>判断码点是否为空白。</summary>
        [[nodiscard]] inline bool IsWhitespace(UInt32 value) noexcept
        {
            return value == 0x20u || (value >= 0x09u && value <= 0x0Du) ||
                   value == 0x85u || value == 0xA0u || value == 0x1680u ||
                   (value >= 0x2000u && value <= 0x200Au) || value == 0x2028u ||
                   value == 0x2029u || value == 0x202Fu || value == 0x205Fu ||
                   value == 0x3000u;
        }

        /// <summary>判断码点是否为标点。</summary>
        [[nodiscard]] inline bool IsPunctuation(UInt32 value) noexcept
        {
            if (value < 0x80u)
            {
                return (value >= 0x21u && value <= 0x2Fu) ||
                       (value >= 0x3Au && value <= 0x40u) ||
                       (value >= 0x5Bu && value <= 0x60u) ||
                       (value >= 0x7Bu && value <= 0x7Eu);
            }
            return (value >= 0x2000u && value <= 0x206Fu) ||
                   (value >= 0x2E00u && value <= 0x2E7Fu) ||
                   (value >= 0x3000u && value <= 0x303Fu) ||
                   (value >= 0xFE10u && value <= 0xFE6Fu) ||
                   (value >= 0xFF01u && value <= 0xFF65u);
        }

        /// <summary>把码点归类为词法单元种类。</summary>
        [[nodiscard]] inline TokenKind Classify(UInt32 value) noexcept
        {
            if (IsWhitespace(value)) { return TokenKind::Whitespace; }
            if (value >= '0' && value <= '9') { return TokenKind::Number; }
            if (IsCjk(value)) { return TokenKind::CjkRun; }
            if ((value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
                (value >= 0x00C0u && value <= 0x02AFu) ||
                (value >= 0x0370u && value <= 0x052Fu) ||
                (value >= 0x0590u && value <= 0x1FFFu))
            {
                return TokenKind::Word;
            }
            if (IsEmojiBase(value)) { return TokenKind::Emoji; }
            if (IsPunctuation(value)) { return TokenKind::Punctuation; }
            return TokenKind::Other;
        }

        /// <summary>消费一个完整表情序列（含修饰符/组合），返回字节数。</summary>
        [[nodiscard]] inline SizeType ConsumeEmoji(const char* data, SizeType length,
                                                   SizeType offset) noexcept
        {
            Decoded first = Decode(data, length, offset);
            SizeType cursor = offset + first.Length;
            if (IsRegionalIndicator(first.CodePoint))
            {
                if (cursor < length)
                {
                    const Decoded second = Decode(data, length, cursor);
                    if (second.Valid && IsRegionalIndicator(second.CodePoint))
                    {
                        cursor += second.Length;
                    }
                }
            }
            while (cursor < length)
            {
                const Decoded extension = Decode(data, length, cursor);
                if (!extension.Valid) { break; }
                if (IsCombiningMark(extension.CodePoint) || IsEmojiModifier(extension.CodePoint))
                {
                    cursor += extension.Length;
                    continue;
                }
                if (extension.CodePoint != 0x200Du) { break; }
                const SizeType joinerEnd = cursor + extension.Length;
                if (joinerEnd >= length) { break; }
                const Decoded joined = Decode(data, length, joinerEnd);
                if (!joined.Valid || !IsEmojiBase(joined.CodePoint)) { break; }
                cursor = joinerEnd + joined.Length;
            }
            return cursor;
        }

        /// <summary>判断相邻两个单元种类是否属于同一连续段。</summary>
        [[nodiscard]] inline bool SameRun(TokenKind kind, TokenKind next) noexcept
        {
            return kind == next && kind != TokenKind::Emoji && kind != TokenKind::Other;
        }
    }

    template <typename Callback>
    /// <summary>扫描输入并按连续段回调。</summary>
    void Scan(StringView input, Callback&& callback)
    {
        const char* data = input.Data();
        const SizeType length = input.Length();
        SizeType cursor = 0;
        Token pending;
        bool hasPending = false;

        auto emit = [&callback, &input](TokenKind kind, SizeType start, SizeType end) -> bool
        {
            Token token;
            token.Kind = kind;
            token.Offset = start;
            token.Length = end - start;
            token.Text = StringView(input.Data() + start, token.Length);
            using Result = std::invoke_result_t<Callback&, const Token&>;
            if constexpr (std::is_same_v<Result, bool>)
            {
                return callback(token);
            }
            else
            {
                callback(token);
                return true;
            }
        };

        auto flush = [&]() -> bool
        {
            if (!hasPending) { return true; }
            const bool keepGoing = emit(pending.Kind, pending.Offset, pending.Offset + pending.Length);
            hasPending = false;
            return keepGoing;
        };

        while (cursor < length)
        {
            const SizeType start = cursor;
            const TokenizerDetail::Decoded decoded = TokenizerDetail::Decode(data, length, cursor);
            if (!decoded.Valid)
            {
                if (!flush()) { return; }
                if (!emit(TokenKind::Other, cursor, cursor + 1)) { return; }
                ++cursor;
                continue;
            }

            const UInt32 value = decoded.CodePoint;
            if (TokenizerDetail::IsCombiningMark(value) || value == 0x200Du ||
                TokenizerDetail::IsEmojiModifier(value))
            {
                if (hasPending)
                {
                    pending.Length += decoded.Length;
                    cursor += decoded.Length;
                    continue;
                }
                if (!emit(TokenKind::Other, start, start + decoded.Length)) { return; }
                cursor += decoded.Length;
                continue;
            }

            const TokenKind kind = TokenizerDetail::Classify(value);
            if (kind == TokenKind::Emoji)
            {
                if (!flush()) { return; }
                cursor = TokenizerDetail::ConsumeEmoji(data, length, cursor);
                if (!emit(TokenKind::Emoji, start, cursor)) { return; }
                continue;
            }

            if (hasPending && TokenizerDetail::SameRun(pending.Kind, kind))
            {
                pending.Length += decoded.Length;
            }
            else
            {
                if (!flush()) { return; }
                pending.Kind = kind;
                pending.Offset = start;
                pending.Length = decoded.Length;
                hasPending = true;
            }
            cursor += decoded.Length;
        }
        (void)flush();
    }

    template <typename Callback>
    /// <summary>扫描裸缓冲区并按连续段回调。</summary>
    void Scan(const char* data, SizeType length, Callback&& callback)
    {
        Scan(StringView(data, length), std::forward<Callback>(callback));
    }

    /// <summary>把输入切分为词法单元列表。</summary>
    [[nodiscard]] inline Collections::List<Token> Tokenize(StringView input)
    {
        Collections::List<Token> result;
        Scan(input, [&result](const Token& token) { result.Add(token); });
        return result;
    }

    /// <summary>把裸缓冲区切分为词法单元列表。</summary>
    [[nodiscard]] inline Collections::List<Token> Tokenize(const char* data, SizeType length)
    {
        return Tokenize(StringView(data, length));
    }
}
