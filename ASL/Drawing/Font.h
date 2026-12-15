#pragma once

// ============================================================================
//  ASL/Drawing/Font.h
//  Font / FontStyle / TextRenderingHint —— 对应 System.Drawing.Font 等
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 原版 .NET 通过 GDI+/FreeType 加载 TTF，这在本库不现实（既要有字体文件，
//     又要有复杂的栅格化器）。这里改成**内置 5×7 点阵字体 + 整数倍缩放**：
//     不依赖任何外部资源，同样的代码在任何平台画出一模一样的字。
//  2. 字号仍按 .NET 的"磅"（point）语义：像素高度 ≈ 磅值 × 96 / 72，
//     缩放因子取整（至少 1 倍），因此 12pt 得到 16px 高度、2 倍缩放。
//  3. 字形表用可读的 '#'/'.' 文本描述，避免二进制数组不可维护；
//     首次使用时解析成位图（每行 5 位）。
//  4. FontStyle 支持 Regular / Bold / Italic / Underline / Strikeout：
//     Bold 用双次绘制（右移 1 像素），Italic 用行偏移，下划线/删除线直接画线。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>与 System.Drawing.FontStyle 对应（可用 | 组合）</summary>
    enum class FontStyle : UInt8
    {
        /// <summary>枚举值 <c>Regular</c>。</summary>
        Regular = 0,
        /// <summary>枚举值 <c>Bold</c>。</summary>
        Bold = 1,
        /// <summary>枚举值 <c>Italic</c>。</summary>
        Italic = 2,
        /// <summary>枚举值 <c>Underline</c>。</summary>
        Underline = 4,
        /// <summary>枚举值 <c>Strikeout</c>。</summary>
        Strikeout = 8,
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr FontStyle operator|(FontStyle left, FontStyle right) noexcept
    {
        return static_cast<FontStyle>(static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>判断当前对象是否具有 <c>HasFontStyle</c> 描述的特征或成员。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] constexpr bool HasFontStyle(FontStyle value, FontStyle flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }

    /// <summary>与 System.Drawing.Text.TextRenderingHint 对应（只区分"是否抗锯齿"）</summary>
    enum class TextRenderingHint : UInt8
    {
        /// <summary>枚举值 <c>SystemDefault</c>。</summary>
        SystemDefault = 0,
        /// <summary>枚举值 <c>SingleBitPerPixelGridFit</c>。</summary>
        SingleBitPerPixelGridFit = 1,
        /// <summary>枚举值 <c>AntiAliasGridFit</c>。</summary>
        AntiAliasGridFit = 2,
        /// <summary>枚举值 <c>AntiAlias</c>。</summary>
        AntiAlias = 3,
    };

    /// <summary>内置 5×7 点阵字体（ASCII 32..126）</summary>
    class BuiltinFont
    {
    public:
        /// <summary>保存 <c>GlyphWidth</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int32 GlyphWidth = 5;
        /// <summary>保存 <c>GlyphHeight</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int32 GlyphHeight = 7;
        /// <summary>字段 <c>CellWidth</c>：保存所属类型的状态。</summary>
        static constexpr Int32 CellWidth = 6;    // 含 1 列字距
        /// <summary>字段 <c>CellHeight</c>：保存所属类型的状态。</summary>
        static constexpr Int32 CellHeight = 8;   // 含 1 行行距

        /// <summary>取某个字符的第 row 行（0..6）的 5 位掩码（最高位是第 0 列）</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <param name="row">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt8 Row(char character, Int32 row) noexcept
        {
            if (character < 32 || character > 126 || row < 0 || row >= GlyphHeight)
            {
                return 0;
            }
            const char* definition = Definition(character);
            Int32 currentRow = 0;
            Int32 column = 0;
            UInt8 mask = 0;
            for (const char* cursor = definition; *cursor != '\0'; ++cursor)
            {
                if (*cursor == '|')
                {
                    if (currentRow == row)
                    {
                        break;
                    }
                    ++currentRow;
                    column = 0;
                    mask = 0;
                    continue;
                }
                if (currentRow == row && column < GlyphWidth)
                {
                    if (*cursor == '#')
                    {
                        mask = static_cast<UInt8>(mask | (1u << (GlyphWidth - 1 - column)));
                    }
                    ++column;
                }
            }
            return mask;
        }

    private:
        /// <summary>'#' 表示实心，'.' 表示空，'|' 分隔行</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* Definition(char character) noexcept
        {
            static const char* table[] = {
                /* ' ' */ ".....|.....|.....|.....|.....|.....|.....",
                /* '!' */ "..#..|..#..|..#..|..#..|..#..|.....|..#..",
                /* '"' */ ".#.#.|.#.#.|.....|.....|.....|.....|.....",
                /* '#' */ ".#.#.|#####|.#.#.|#####|.#.#.|.....|.....",
                /* '$' */ "..#..|.####|#.#..|.###.|..#.#|####.|..#..",
                /* '%' */ "##..#|##..#|...#.|..#..|.#...|#..##|#..##",
                /* '&' */ ".##..|#..#.|.##..|.##.#|#..#.|#...#|.###.",
                /* '\''*/ "..#..|..#..|.....|.....|.....|.....|.....",
                /* '(' */ "...#.|..#..|.#...|.#...|.#...|..#..|...#.",
                /* ')' */ ".#...|..#..|...#.|...#.|...#.|..#..|.#...",
                /* '*' */ ".....|#.#.#|.###.|#####|.###.|#.#.#|.....",
                /* '+' */ ".....|..#..|..#..|#####|..#..|..#..|.....",
                /* ',' */ ".....|.....|.....|.....|..##.|..#..|.#...",
                /* '-' */ ".....|.....|.....|#####|.....|.....|.....",
                /* '.' */ ".....|.....|.....|.....|.....|..##.|..##.",
                /* '/' */ "....#|...#.|..#..|..#..|.#...|#....|.....",
                /* '0' */ ".###.|#...#|#..##|#.#.#|##..#|#...#|.###.",
                /* '1' */ "..#..|.##..|..#..|..#..|..#..|..#..|.###.",
                /* '2' */ ".###.|#...#|....#|...#.|..#..|.#...|#####",
                /* '3' */ "#####|...#.|..#..|...#.|....#|#...#|.###.",
                /* '4' */ "...#.|..##.|.#.#.|#..#.|#####|...#.|...#.",
                /* '5' */ "#####|#....|####.|....#|....#|#...#|.###.",
                /* '6' */ "..##.|.#...|#....|####.|#...#|#...#|.###.",
                /* '7' */ "#####|....#|...#.|..#..|.#...|.#...|.#...",
                /* '8' */ ".###.|#...#|#...#|.###.|#...#|#...#|.###.",
                /* '9' */ ".###.|#...#|#...#|.####|....#|...#.|.##..",
                /* ':' */ ".....|..##.|..##.|.....|..##.|..##.|.....",
                /* ';' */ ".....|..##.|..##.|.....|..##.|..#..|.#...",
                /* '<' */ "...#.|..#..|.#...|#....|.#...|..#..|...#.",
                /* '=' */ ".....|.....|#####|.....|#####|.....|.....",
                /* '>' */ ".#...|..#..|...#.|....#|...#.|..#..|.#...",
                /* '?' */ ".###.|#...#|....#|...#.|..#..|.....|..#..",
                /* '@' */ ".###.|#...#|#.###|#.#.#|#.###|#....|.###.",
                /* 'A' */ ".###.|#...#|#...#|#####|#...#|#...#|#...#",
                /* 'B' */ "####.|#...#|#...#|####.|#...#|#...#|####.",
                /* 'C' */ ".###.|#...#|#....|#....|#....|#...#|.###.",
                /* 'D' */ "####.|#...#|#...#|#...#|#...#|#...#|####.",
                /* 'E' */ "#####|#....|#....|####.|#....|#....|#####",
                /* 'F' */ "#####|#....|#....|####.|#....|#....|#....",
                /* 'G' */ ".###.|#...#|#....|#.###|#...#|#...#|.####",
                /* 'H' */ "#...#|#...#|#...#|#####|#...#|#...#|#...#",
                /* 'I' */ ".###.|..#..|..#..|..#..|..#..|..#..|.###.",
                /* 'J' */ "..###|...#.|...#.|...#.|...#.|#..#.|.##..",
                /* 'K' */ "#...#|#..#.|#.#..|##...|#.#..|#..#.|#...#",
                /* 'L' */ "#....|#....|#....|#....|#....|#....|#####",
                /* 'M' */ "#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#",
                /* 'N' */ "#...#|#...#|##..#|#.#.#|#..##|#...#|#...#",
                /* 'O' */ ".###.|#...#|#...#|#...#|#...#|#...#|.###.",
                /* 'P' */ "####.|#...#|#...#|####.|#....|#....|#....",
                /* 'Q' */ ".###.|#...#|#...#|#...#|#.#.#|#..#.|.##.#",
                /* 'R' */ "####.|#...#|#...#|####.|#.#..|#..#.|#...#",
                /* 'S' */ ".####|#....|#....|.###.|....#|....#|####.",
                /* 'T' */ "#####|..#..|..#..|..#..|..#..|..#..|..#..",
                /* 'U' */ "#...#|#...#|#...#|#...#|#...#|#...#|.###.",
                /* 'V' */ "#...#|#...#|#...#|#...#|#...#|.#.#.|..#..",
                /* 'W' */ "#...#|#...#|#...#|#.#.#|#.#.#|##.##|#...#",
                /* 'X' */ "#...#|#...#|.#.#.|..#..|.#.#.|#...#|#...#",
                /* 'Y' */ "#...#|#...#|.#.#.|..#..|..#..|..#..|..#..",
                /* 'Z' */ "#####|....#|...#.|..#..|.#...|#....|#####",
                /* '[' */ "..###|..#..|..#..|..#..|..#..|..#..|..###",
                /* '\\'*/ "#....|.#...|..#..|..#..|...#.|....#|.....",
                /* ']' */ "###..|..#..|..#..|..#..|..#..|..#..|###..",
                /* '^' */ "..#..|.#.#.|#...#|.....|.....|.....|.....",
                /* '_' */ ".....|.....|.....|.....|.....|.....|#####",
                /* '`' */ ".#...|..#..|.....|.....|.....|.....|.....",
                /* 'a' */ ".....|.....|.###.|....#|.####|#...#|.####",
                /* 'b' */ "#....|#....|####.|#...#|#...#|#...#|####.",
                /* 'c' */ ".....|.....|.###.|#....|#....|#...#|.###.",
                /* 'd' */ "....#|....#|.####|#...#|#...#|#...#|.####",
                /* 'e' */ ".....|.....|.###.|#...#|#####|#....|.###.",
                /* 'f' */ "..##.|.#..#|.#...|####.|.#...|.#...|.#...",
                /* 'g' */ ".....|.####|#...#|#...#|.####|....#|.###.",
                /* 'h' */ "#....|#....|####.|#...#|#...#|#...#|#...#",
                /* 'i' */ "..#..|.....|.##..|..#..|..#..|..#..|.###.",
                /* 'j' */ "...#.|.....|..##.|...#.|...#.|#..#.|.##..",
                /* 'k' */ "#....|#....|#..#.|#.#..|##...|#.#..|#..#.",
                /* 'l' */ ".##..|..#..|..#..|..#..|..#..|..#..|.###.",
                /* 'm' */ ".....|.....|##.#.|#.#.#|#.#.#|#.#.#|#.#.#",
                /* 'n' */ ".....|.....|####.|#...#|#...#|#...#|#...#",
                /* 'o' */ ".....|.....|.###.|#...#|#...#|#...#|.###.",
                /* 'p' */ ".....|####.|#...#|#...#|####.|#....|#....",
                /* 'q' */ ".....|.####|#...#|#...#|.####|....#|....#",
                /* 'r' */ ".....|.....|#.##.|##..#|#....|#....|#....",
                /* 's' */ ".....|.....|.####|#....|.###.|....#|####.",
                /* 't' */ ".#...|.#...|####.|.#...|.#...|.#..#|..##.",
                /* 'u' */ ".....|.....|#...#|#...#|#...#|#..##|.##.#",
                /* 'v' */ ".....|.....|#...#|#...#|#...#|.#.#.|..#..",
                /* 'w' */ ".....|.....|#...#|#...#|#.#.#|#.#.#|.#.#.",
                /* 'x' */ ".....|.....|#...#|.#.#.|..#..|.#.#.|#...#",
                /* 'y' */ ".....|#...#|#...#|#...#|.####|....#|.###.",
                /* 'z' */ ".....|.....|#####|...#.|..#..|.#...|#####",
                /* '{' */ "...##|..#..|..#..|.#...|..#..|..#..|...##",
                /* '|' */ "..#..|..#..|..#..|..#..|..#..|..#..|..#..",
                /* '}' */ "##...|..#..|..#..|...#.|..#..|..#..|##...",
                /* '~' */ ".....|.....|.#...|#.#.#|...#.|.....|.....",
            };
            const Int32 index = static_cast<Int32>(character) - 32;
            if (index < 0 || index >= static_cast<Int32>(sizeof(table) / sizeof(table[0])))
            {
                return table[0];
            }
            return table[index];
        }
    };

    /// <summary>与 System.Drawing.Font 对应（内置点阵字体的参数化视图）</summary>
    class Font
    {
    private:
        /// <summary>保存 <c>familyName</c> 的状态；类型与取值范围见声明。</summary>
        String familyName;
        /// <summary>保存 <c>sizeInPoints</c> 的状态；类型与取值范围见声明。</summary>
        Float32 sizeInPoints;
        /// <summary>保存 <c>style</c> 的状态；类型与取值范围见声明。</summary>
        FontStyle style;
        /// <summary>保存 <c>scale</c> 的状态；类型与取值范围见声明。</summary>
        Int32 scale;

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="points">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 ComputeScale(Float32 points) noexcept
        {
            if (points <= 0.0f)
            {
                return 1;
            }
            // 磅 → 像素（96 DPI），再换算成 7 行点阵的整数倍
            const Float32 pixels = points * 96.0f / 72.0f;
            Int32 factor = static_cast<Int32>(pixels / static_cast<Float32>(BuiltinFont::GlyphHeight) + 0.5f);
            if (factor < 1)
            {
                factor = 1;
            }
            if (factor > 16)
            {
                factor = 16;   // 再大就没有意义了（会糊成色块）
            }
            return factor;
        }

    public:
        /// <summary>提供 <c>Font</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Font()
            : familyName(String("Builtin 5x7"))
            , sizeInPoints(9.0f)
            , style(FontStyle::Regular)
            , scale(ComputeScale(9.0f))
        {}

        /// <summary>提供 <c>Font</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="points">其类型与用途由方法签名决定。</param>
        /// <param name="fontStyle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Font(Float32 points, FontStyle fontStyle = FontStyle::Regular)
            : familyName(String("Builtin 5x7"))
            , sizeInPoints(points)
            , style(fontStyle)
            , scale(ComputeScale(points))
        {}

        /// <summary>提供 <c>Font</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="family">其类型与用途由方法签名决定。</param>
        /// <param name="points">其类型与用途由方法签名决定。</param>
        /// <param name="fontStyle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Font(const String& family, Float32 points, FontStyle fontStyle = FontStyle::Regular)
            : familyName(family)
            , sizeInPoints(points)
            , style(fontStyle)
            , scale(ComputeScale(points))
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return familyName; }
        /// <summary>返回 <c>Size</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Float32 Size() const noexcept { return sizeInPoints; }
        /// <summary>提供 <c>Style</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FontStyle Style() const noexcept { return style; }

        /// <summary>缩放倍数（1 表示原生 5×7）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 ScaleFactor() const noexcept { return scale; }

        /// <summary>字体高度（像素）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Height() const noexcept { return BuiltinFont::GlyphHeight * scale; }

        /// <summary>单行行距（像素）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 LineHeight() const noexcept { return BuiltinFont::CellHeight * scale; }

        /// <summary>判断 <c>IsBold</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsBold() const noexcept { return HasFontStyle(style, FontStyle::Bold); }
        /// <summary>判断 <c>IsItalic</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsItalic() const noexcept { return HasFontStyle(style, FontStyle::Italic); }
        /// <summary>判断 <c>IsUnderline</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsUnderline() const noexcept { return HasFontStyle(style, FontStyle::Underline); }
        /// <summary>判断 <c>IsStrikeout</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsStrikeout() const noexcept { return HasFontStyle(style, FontStyle::Strikeout); }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
