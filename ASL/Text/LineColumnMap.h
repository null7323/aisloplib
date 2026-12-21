// ASL/Text/LineColumnMap.h
// 字节偏移到行列定位
#ifndef ASL_TEXT_LINECOLUMNMAP_H
#define ASL_TEXT_LINECOLUMNMAP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>字节偏移到行列定位工具。</summary>
    class LineColumnMap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineColumnMap() = delete;
        /// <summary>把文本中的字节偏移转换为 1 起算的行号与列号。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">字节偏移，允许等于文本长度。</param>
        /// <param name="line">输出行号（从 1 开始）。</param>
        /// <param name="column">输出列号（从 1 开始）。</param>
        /// <returns>偏移在有效范围内返回 true。</returns>
        [[nodiscard]] static bool Locate(StringView text, SizeType offset,
                                         SizeType& line, SizeType& column)
        {
            if (offset > text.Length()) { return false; }
            line = 1;
            column = 1;
            for (SizeType i = 0; i < offset; ++i)
            {
                if (text[i] == '\n') { ++line; column = 1; }
                else { ++column; }
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_LINECOLUMNMAP_H
