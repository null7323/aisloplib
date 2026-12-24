#pragma once

// ============================================================================
//  ASL/Formats/ChessFen.h
//  Forsyth–Edwards Notation（FEN）棋局位置读写与合法性校验
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>FEN 棋局位置。</summary>
    struct ChessFenDocument
    {
        /// <summary>棋子摆放（8 段以 '/' 分隔）。</summary>
        String Placement = String("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR");
        /// <summary>是否白方走棋。</summary>
        bool WhiteToMove = true;
        /// <summary>易位权利（KQkq 子集或 "-"）。</summary>
        String Castling = String("KQkq");
        /// <summary>吃过路兵目标格（如 e3）或 "-"。</summary>
        String EnPassant = String("-");
        /// <summary>半回合计数（50 步规则）。</summary>
        Int32 HalfmoveClock = 0;
        /// <summary>回合数（从 1 开始）。</summary>
        Int32 FullmoveNumber = 1;
    };

    /// <summary>FEN 编解码器。</summary>
    class ChessFen final
    {
    public:
        /// <summary>解析 FEN 文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, ChessFenDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const String text = String(input.Trim());
            if (text.IsEmpty()) { return Fail(error, "empty FEN"); }
            Collections::List<String> fields;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType space = start;
                while (space < text.Length() && text[space] != ' ' && text[space] != '\t')
                {
                    ++space;
                }
                if (space > start) { fields.PushBack(text.SubString(start, space - start)); }
                if (space >= text.Length()) { break; }
                start = space + 1;
                while (start < text.Length() && (text[start] == ' ' || text[start] == '\t'))
                {
                    ++start;
                }
                if (start >= text.Length()) { break; }
            }
            if (fields.Count() != 6)
            {
                return Fail(error, "FEN requires 6 fields");
            }
            ChessFenDocument document;
            if (!ValidatePlacement(StringView(fields[0])))
            {
                return Fail(error, "invalid board placement");
            }
            document.Placement = fields[0];
            if (fields[1] != String("w") && fields[1] != String("b"))
            {
                return Fail(error, "invalid side to move");
            }
            document.WhiteToMove = fields[1] == String("w");
            if (!ValidateCastling(StringView(fields[2])))
            {
                return Fail(error, "invalid castling rights");
            }
            document.Castling = fields[2];
            if (!ValidateEnPassant(StringView(fields[3])))
            {
                return Fail(error, "invalid en passant square");
            }
            document.EnPassant = fields[3];
            if (!ParseNonNegative(StringView(fields[4]), document.HalfmoveClock) ||
                !ParseNonNegative(StringView(fields[5]), document.FullmoveNumber) ||
                document.FullmoveNumber < 1)
            {
                return Fail(error, "invalid move counters");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出规范 FEN 文本；非法位置返回空串。</summary>
        [[nodiscard]] static String Write(const ChessFenDocument& document)
        {
            if (!ValidatePlacement(StringView(document.Placement)) ||
                !ValidateCastling(StringView(document.Castling)) ||
                !ValidateEnPassant(StringView(document.EnPassant)) ||
                document.HalfmoveClock < 0 || document.FullmoveNumber < 1)
            {
                return String();
            }
            String output = document.Placement;
            output.Append(String(" ") + String(document.WhiteToMove ? "w" : "b"));
            output.Append(String(" ") + document.Castling);
            output.Append(String(" ") + document.EnPassant);
            output.Append(String(" ") + Int(document.HalfmoveClock));
            output.Append(String(" ") + Int(document.FullmoveNumber));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static String Int(Int32 value)
        {
            return String(std::to_string(value).c_str());
        }

        [[nodiscard]] static bool ValidatePlacement(StringView placement)
        {
            SizeType pos = 0;
            for (int rank = 0; rank < 8; ++rank)
            {
                int files = 0;
                while (pos < placement.Length() && placement[pos] != '/')
                {
                    const char ch = placement[pos++];
                    if (ch >= '1' && ch <= '8')
                    {
                        files += ch - '0';
                        if (files > 8) { return false; }
                    }
                    else if (ch == 'p' || ch == 'n' || ch == 'b' || ch == 'r' ||
                             ch == 'q' || ch == 'k' || ch == 'P' || ch == 'N' ||
                             ch == 'B' || ch == 'R' || ch == 'Q' || ch == 'K')
                    {
                        if (++files > 8) { return false; }
                    }
                    else
                    {
                        return false;
                    }
                }
                if (files != 8) { return false; }
                if (rank < 7)
                {
                    if (pos >= placement.Length() || placement[pos] != '/') { return false; }
                    ++pos;
                }
            }
            return pos == placement.Length();
        }

        [[nodiscard]] static bool ValidateCastling(StringView castling)
        {
            if (castling.Equals(StringView("-"))) { return true; }
            if (castling.IsEmpty() || castling.Length() > 4) { return false; }
            bool seen[4] = {false, false, false, false};
            const SizeType castlingLength = castling.Length();
            for (SizeType i = 0; i < castlingLength; ++i)
            {
                int index = -1;
                if (castling[i] == 'K') { index = 0; }
                else if (castling[i] == 'Q') { index = 1; }
                else if (castling[i] == 'k') { index = 2; }
                else if (castling[i] == 'q') { index = 3; }
                else { return false; }
                if (seen[index]) { return false; }
                seen[index] = true;
            }
            return true;
        }

        [[nodiscard]] static bool ValidateEnPassant(StringView square)
        {
            if (square.Equals(StringView("-"))) { return true; }
            if (square.Length() != 2) { return false; }
            if (square[0] < 'a' || square[0] > 'h') { return false; }
            return square[1] == '3' || square[1] == '6';
        }

        [[nodiscard]] static bool ParseNonNegative(StringView text, Int32& value)
        {
            if (text.IsEmpty() || text.Length() > 6) { return false; }
            Int32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                result = result * 10 + (text[i] - '0');
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::Formats
