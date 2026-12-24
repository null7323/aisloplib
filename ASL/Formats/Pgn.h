// ============================================================================
//  ASL/Formats/Pgn.h
//  PGN（Portable Game Notation）棋谱读写
//
//    * 解析 [Name "value"] 标签对（支持 \" \\ \n \t 转义）；
//    * 解析走法记号与 {注释}，忽略行尾 ; 注释；
//    * 写出规范标签与空格分隔记号；未闭合标签/注释/缺引号报错不改输出。
// ============================================================================
#ifndef ASL_FORMATS_PGN_H
#define ASL_FORMATS_PGN_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>PGN 标签对。</summary>
    struct PgnTag final
    {
        /// <summary>标签名（如 Event、White）。</summary>
        String Name;
        /// <summary>标签值（已反转义）。</summary>
        String Value;
    };

    /// <summary>PGN 走法记号或注释。</summary>
    struct PgnToken final
    {
        /// <summary>记号文本；注释时为花括号内文本。</summary>
        String Text;
        /// <summary>是否为 {..} 注释。</summary>
        bool Comment = false;
    };

    /// <summary>PGN 对局。</summary>
    struct PgnGame final
    {
        /// <summary>标签对列表。</summary>
        Collections::List<PgnTag> Tags;
        /// <summary>走法记号与注释列表（含结果记号）。</summary>
        Collections::List<PgnToken> Moves;
    };

    /// <summary>PGN 解析与写出。</summary>
    class Pgn final
    {
    public:
        /// <summary>解析 PGN 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, PgnGame& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            PgnGame game;
            SizeType i = 0;
            SkipSpace(text, i);
            while (i < text.Length() && text[i] == '[')
            {
                ++i;
                SkipSpace(text, i);
                const SizeType nameStart = i;
                while (i < text.Length() && text[i] != ' ' && text[i] != '\t' &&
                       text[i] != '"' && text[i] != ']')
                {
                    ++i;
                }
                if (i == nameStart) { return Fail(error, "missing tag name"); }
                PgnTag tag;
                tag.Name = String(text.Data() + nameStart, i - nameStart);
                SkipSpace(text, i);
                if (i >= text.Length() || text[i] != '"') { return Fail(error, "missing quote"); }
                ++i;
                String value;
                bool closed = false;
                const SizeType textLength = text.Length();
                while (i < textLength)
                {
                    const char ch = text[i++];
                    if (ch == '"') { closed = true; break; }
                    if (ch == '\\')
                    {
                        if (i >= text.Length()) { return Fail(error, "dangling escape"); }
                        const char esc = text[i++];
                        if (esc == 'n') { value.PushBack('\n'); }
                        else if (esc == 't') { value.PushBack('\t'); }
                        else { value.PushBack(esc); }
                        continue;
                    }
                    value.PushBack(ch);
                }
                if (!closed) { return Fail(error, "unclosed tag value"); }
                tag.Value = std::move(value);
                SkipSpace(text, i);
                if (i >= text.Length() || text[i] != ']') { return Fail(error, "missing ]"); }
                ++i;
                game.Tags.PushBack(std::move(tag));
                SkipSpace(text, i);
            }
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                SkipSpace(text, i);
                if (i >= text.Length()) { break; }
                const char ch = text[i];
                if (ch == ';')
                {
                    while (i < text.Length() && text[i] != '\n' && text[i] != '\r') { ++i; }
                    continue;
                }
                if (ch == '{')
                {
                    ++i;
                    const SizeType start = i;
                    while (i < text.Length() && text[i] != '}') { ++i; }
                    if (i >= text.Length()) { return Fail(error, "unclosed comment"); }
                    PgnToken token;
                    token.Text = String(text.Data() + start, i - start);
                    token.Comment = true;
                    ++i;
                    game.Moves.PushBack(std::move(token));
                    continue;
                }
                if (ch == '}' || ch == ']') { return Fail(error, "unexpected delimiter"); }
                if (ch == '(' || ch == ')')
                {
                    PgnToken token;
                    token.Text = String(1, ch);
                    game.Moves.PushBack(std::move(token));
                    ++i;
                    continue;
                }
                const SizeType start = i;
                while (i < text.Length() && text[i] != ' ' && text[i] != '\t' &&
                       text[i] != '\r' && text[i] != '\n' && text[i] != '{' &&
                       text[i] != '}' && text[i] != '(' && text[i] != ')' &&
                       text[i] != ';')
                {
                    ++i;
                }
                PgnToken token;
                token.Text = String(text.Data() + start, i - start);
                game.Moves.PushBack(std::move(token));
            }
            output = std::move(game);
            return true;
        }

        /// <summary>写出 PGN 文本。</summary>
        /// <param name="game">对局。</param>
        /// <returns>PGN 文本；标签或注释非法时返回空串。</returns>
        [[nodiscard]] static String Write(const PgnGame& game)
        {
            String output;
            for (const PgnTag& tag : game.Tags)
            {
                if (tag.Name.IsEmpty()) { return String(); }
                output.Append(String("["));
                output.Append(tag.Name);
                output.Append(String(" \""));
                for (SizeType i = 0; i < tag.Value.Length(); ++i)
                {
                    const char ch = tag.Value[i];
                    if (ch == '"' || ch == '\\') { output.PushBack('\\'); output.PushBack(ch); }
                    else if (ch == '\n') { output.Append(String("\\n")); }
                    else if (ch == '\t') { output.Append(String("\\t")); }
                    else { output.PushBack(ch); }
                }
                output.Append(String("\"]\n"));
            }
            if (game.Tags.Count() > 0 && game.Moves.Count() > 0) { output.PushBack('\n'); }
            for (SizeType i = 0; i < game.Moves.Count(); ++i)
            {
                const PgnToken& token = game.Moves[i];
                if (token.Comment)
                {
                    if (token.Text.Contains(StringView("}"))) { return String(); }
                    if (i > 0) { output.PushBack(' '); }
                    output.PushBack('{');
                    output.Append(token.Text);
                    output.PushBack('}');
                }
                else
                {
                    if (i > 0) { output.PushBack(' '); }
                    output.Append(token.Text);
                }
            }
            if (game.Moves.Count() > 0) { output.PushBack('\n'); }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void SkipSpace(StringView text, SizeType& i)
        {
            while (i < text.Length() && (text[i] == ' ' || text[i] == '\t' ||
                                         text[i] == '\r' || text[i] == '\n'))
            {
                ++i;
            }
        }
    };
}  // namespace ASL::Formats
#endif
