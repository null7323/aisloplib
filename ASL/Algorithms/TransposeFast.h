// ============================================================================
//  ASL/Algorithms/TransposeFast.h
//  矩阵转置、90 度旋转与翻转：行主序索引映射 + 单次拷贝
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  图像像素块、棋盘与网格状态经常需要转置或旋转 90 度。逐行逐列随机
//  访问或在循环里交换坐标容易写错边界；本文件把目标位置由源坐标直接
//  计算，顺时针旋转满足 dst[c*n + (n-1-r)] = src[r*n + c]，并提供水平、
//  垂直翻转与转置，全部接受调用方缓冲区且不分配。
// ============================================================================
#ifndef ASL_ALGORITHMS_TRANSPOSEFAST_H
#define ASL_ALGORITHMS_TRANSPOSEFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>行主序矩阵转置、旋转与翻转工具。</summary>
    class TransposeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TransposeFast() = delete;

        /// <summary>把 rows×cols 行主序矩阵转置为 cols×rows。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源矩阵。</param>
        /// <param name="destination">目标矩阵，不得与源重叠。</param>
        /// <param name="rows">源行数。</param>
        /// <param name="cols">源列数。</param>
        /// <returns>完成返回 true；空指针返回 false，空矩阵直接返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Transpose(const T* source, T* destination,
                                              SizeType rows, SizeType cols)
        {
            if (rows == 0 || cols == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[c * rows + r] = source[r * cols + c];
                }
            }
            return true;
        }

        /// <summary>顺时针旋转 size×size 方阵 90 度。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源方阵。</param>
        /// <param name="destination">目标方阵，不得与源重叠。</param>
        /// <param name="size">方阵边长。</param>
        /// <returns>完成返回 true；空指针返回 false，空矩阵返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Rotate90Clockwise(const T* source,
                                                      T* destination,
                                                      SizeType size)
        {
            if (size == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = 0; c < size; ++c)
                {
                    destination[c * size + (size - 1 - r)] = source[r * size + c];
                }
            }
            return true;
        }

        /// <summary>逆时针旋转 size×size 方阵 90 度。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源方阵。</param>
        /// <param name="destination">目标方阵，不得与源重叠。</param>
        /// <param name="size">方阵边长。</param>
        /// <returns>完成返回 true；空指针返回 false，空矩阵返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Rotate90CounterClockwise(const T* source,
                                                             T* destination,
                                                             SizeType size)
        {
            if (size == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = 0; c < size; ++c)
                {
                    destination[(size - 1 - c) * size + r] = source[r * size + c];
                }
            }
            return true;
        }

        /// <summary>水平翻转 rows×cols 矩阵（每行左右镜像）。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源矩阵。</param>
        /// <param name="destination">目标矩阵，不得与源重叠。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>完成返回 true；空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool FlipHorizontal(const T* source, T* destination,
                                                   SizeType rows, SizeType cols)
        {
            if (rows == 0 || cols == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[r * cols + (cols - 1 - c)] = source[r * cols + c];
                }
            }
            return true;
        }

        /// <summary>垂直翻转 rows×cols 矩阵（行顺序上下颠倒）。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="source">源矩阵。</param>
        /// <param name="destination">目标矩阵，不得与源重叠。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>完成返回 true；空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool FlipVertical(const T* source, T* destination,
                                                 SizeType rows, SizeType cols)
        {
            if (rows == 0 || cols == 0) { return true; }
            if (source == nullptr || destination == nullptr) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[(rows - 1 - r) * cols + c] = source[r * cols + c];
                }
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_TRANSPOSEFAST_H
