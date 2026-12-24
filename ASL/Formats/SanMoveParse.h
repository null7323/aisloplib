// ASL/Formats/SanMoveParse.h
// SAN 标准代数记谱的着法
#ifndef ASL_FORMATS_SANMOVEPARSE_H
#define ASL_FORMATS_SANMOVEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SAN 着法的解析结果。</summary>
    struct SanFields
    {
        /// <summary>棋子字母：K/Q/R/B/N；兵为 'P'。</summary>
        char Piece = 'P';
        /// <summary>是否为吃子着法（含 'x'）。</summary>
        bool Capture = false;
        /// <summary>是否将军或绝杀（含 '+' 或 '#'）。</summary>
        bool Check = false;
        /// <summary>是否易位（O-O / O-O-O / 0-0 / 0-0-0）。</summary>
        bool Castle = false;
        /// <summary>目标格，如 f3；易位或无法定位时为空。</summary>
        String Target;
    };

    /// <summary>SAN 着法解析器：首字母是棋子，'x' 吃子，末两位字母数字是目标格。</summary>
    class SanMoveParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SanMoveParse() = delete;
        /// <summary>解析一条 SAN 着法。</summary>
        /// <param name="text">着法文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>文本含非法字符或为空时返回 false。</returns>
        static bool Parse(StringView text, SanFields& fields)
        {
            const StringView move = text.Trim();
            if (!IsWellFormed(move)) { return false; }
            SanFields result;
            result.Capture = move.Contains('x');
            result.Check = move.Contains('+') || move.Contains('#');
            const char first = move[0];
            if (first == 'O' || first == '0')
            {
                result.Castle = true;
                result.Piece = 'K';
            }
            else if (first >= 'A' && first <= 'Z')
            {
                result.Piece = first;
            }
            if (!result.Castle) { result.Target = LastSquare(move); }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断着法文本是否只含 SAN 合法字符。</summary>
        /// <param name="move">着法文本。</param>
        /// <returns>非空且全部字符合法时返回 true。</returns>
        static bool IsWellFormed(StringView move) noexcept
        {
            if (move.IsEmpty()) { return false; }
            const SizeType moveLength = move.Length();
            for (SizeType index = 0; index < moveLength; ++index)
            {
                const char ch = move[index];
                if (ch >= 'a' && ch <= 'h') { continue; }
                if (ch >= '1' && ch <= '8') { continue; }
                if (ch == 'K' || ch == 'Q' || ch == 'R' || ch == 'B' || ch == 'N') { continue; }
                if (ch == 'O' || ch == '0') { continue; }
                if (ch == 'x' || ch == '+' || ch == '#' || ch == '=' || ch == '-') { continue; }
                return false;
            }
            return true;
        }
        /// <summary>取着法末尾的目标格。</summary>
        /// <param name="move">着法文本。</param>
        /// <returns>形如 f3 的两字符格名；无法定位时为空串。</returns>
        static String LastSquare(StringView move)
        {
            SizeType end = move.Length();
            while (end > 0 && (move[end - 1] == '+' || move[end - 1] == '#' ||
                               move[end - 1] == '!' || move[end - 1] == '?'))
            {
                --end;
            }
            if (end < 2) { return String(); }
            const char file = move[end - 2];
            const char rank = move[end - 1];
            if (file < 'a' || file > 'h' || rank < '1' || rank > '8') { return String(); }
            return String(move.SubString(end - 2, 2));
        }
    };
}
#endif  // ASL_FORMATS_SANMOVEPARSE_H
