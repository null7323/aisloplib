// ASL/Formats/FenPosition.h
// FEN 国际象棋局面串
#ifndef ASL_FORMATS_FENPOSITION_H
#define ASL_FORMATS_FENPOSITION_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>FEN 局面的六个字段。</summary>
    struct FenFields
    {
        /// <summary>棋子布局，8 段以 '/' 分隔。</summary>
        String Placement;
        /// <summary>行棋方：'w' 白方，'b' 黑方。</summary>
        char ActiveColor = 'w';
        /// <summary>易位权限，如 KQkq；无易位为 "-"。</summary>
        String Castling;
        /// <summary>吃过路兵目标格；没有则为 "-"。</summary>
        String EnPassant;
        /// <summary>半回合计数。</summary>
        SizeType Halfmove = 0;
        /// <summary>全回合编号，从 1 开始。</summary>
        SizeType Fullmove = 1;
    };

    /// <summary>FEN 局面串解析器：按空格切成 6 段并校验棋盘布局。</summary>
    class FenPosition final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FenPosition() = delete;
        /// <summary>解析 FEN 局面串。</summary>
        /// <param name="text">局面串。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>成功返回段数 6，失败返回 0。</returns>
        static SizeType Parse(StringView text, FenFields& fields)
        {
            const Collections::List<StringView> parts = text.Trim().Split(' ');
            if (parts.Count() != 6 || !IsPlacement(parts[0])) { return 0; }
            const char color = parts[1].Length() == 1 ? parts[1][0] : '\0';
            if (color != 'w' && color != 'b') { return 0; }
            SizeType halfmove = 0;
            SizeType fullmove = 0;
            if (!TrySize(parts[4], halfmove) || !TrySize(parts[5], fullmove)) { return 0; }
            FenFields result;
            result.Placement = String(parts[0]);
            result.ActiveColor = color;
            result.Castling = String(parts[2]);
            result.EnPassant = String(parts[3]);
            result.Halfmove = halfmove;
            result.Fullmove = fullmove;
            fields = std::move(result);
            return parts.Count();
        }
        /// <summary>判断棋盘段是否合法。</summary>
        /// <param name="placement">棋盘段。</param>
        /// <returns>8 段且每段合计 8 格时返回 true。</returns>
        static bool IsPlacement(StringView placement) noexcept
        {
            const Collections::List<StringView> ranks = placement.Split('/');
            if (ranks.Count() != 8) { return false; }
            for (SizeType index = 0; index < ranks.Count(); ++index) { if (CountSquares(ranks[index]) != 8) { return false; } }
            return true;
        }
        /// <summary>统计一段棋盘的格数。</summary>
        /// <param name="rank">单行棋盘段。</param>
        /// <returns>字母按 1 格、数字按数值累加的结果。</returns>
        static SizeType CountSquares(StringView rank) noexcept
        {
            SizeType squares = 0;
            const SizeType rankLength = rank.Length();
            for (SizeType index = 0; index < rankLength; ++index)
            {
                squares += (rank[index] >= '1' && rank[index] <= '8') ? static_cast<SizeType>(rank[index] - '0') : 1;
            }
            return squares;
        }
    private:
        /// <summary>把纯数字文本转成整数。</summary>
        /// <returns>非空且全为数字时返回 true。</returns>
        static bool TrySize(StringView text, SizeType& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] < '0' || text[index] > '9') { return false; }
                result = result * 10 + static_cast<SizeType>(text[index] - '0');
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_FENPOSITION_H
