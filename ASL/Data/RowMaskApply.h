// ASL/Data/RowMaskApply.h
// 行掩码筛选
#ifndef ASL_DATA_ROWMASKAPPLY_H
#define ASL_DATA_ROWMASKAPPLY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>行掩码筛选工具。</summary>
    class RowMaskApply final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RowMaskApply() = delete;
        /// <summary>按等长掩码保留行中对应字符，其余以空格替代。</summary>
        /// <param name="row">输入行文本。</param>
        /// <param name="mask">等长掩码文本。</param>
        /// <param name="keepChar">掩码中表示保留的字符，默认 '1'。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>行与掩码长度一致返回 true。</returns>
        [[nodiscard]] static bool Apply(StringView row, StringView mask, char keepChar, String& output)
        {
            output.Clear();
            output.Reserve(mask.Length());
            if (row.Length() != mask.Length()) { return false; }
            const SizeType rowLength = row.Length();
            for (SizeType i = 0; i < rowLength; ++i)
            {
                output.PushBack(mask[i] == keepChar ? row[i] : ' ');
            }
            return true;
        }
    };
}
#endif  // ASL_DATA_ROWMASKAPPLY_H
