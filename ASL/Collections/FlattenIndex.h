// ASL/Collections/FlattenIndex.h
// 二维下标扁平化
#ifndef ASL_COLLECTIONS_FLATTENINDEX_H
#define ASL_COLLECTIONS_FLATTENINDEX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>二维下标扁平化工具。</summary>
    class FlattenIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FlattenIndex() = delete;
        /// <summary>将二维行列下标转换为行主序一维下标。</summary>
        /// <param name="row">行下标（从 0 开始）。</param>
        /// <param name="col">列下标（从 0 开始）。</param>
        /// <param name="cols">每行列数。</param>
        /// <returns>一维下标；cols 为 0 时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType ToLinear(SizeType row, SizeType col, SizeType cols)
        {
            return cols == 0 ? InvalidIndex : row * cols + col;
        }
        /// <summary>将行主序一维下标还原为行列下标。</summary>
        /// <param name="linear">一维下标。</param>
        /// <param name="cols">每行列数。</param>
        /// <param name="row">输出行下标。</param>
        /// <param name="col">输出列下标。</param>
        /// <returns>cols 为 0 时返回 false。</returns>
        [[nodiscard]] static bool ToRowCol(SizeType linear, SizeType cols,
                                           SizeType& row, SizeType& col)
        {
            if (cols == 0) { return false; }
            row = linear / cols;
            col = linear % cols;
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_FLATTENINDEX_H
