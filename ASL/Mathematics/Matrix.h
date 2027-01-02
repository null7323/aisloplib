#pragma once

// ============================================================================
//  ASL/Mathematics/Matrix.h
//  Matrix<T> —— 稠密行主序矩阵与基础线性代数
//
//  这不是 .NET 的对应物（BCL 里没有矩阵类型），而是按 Boost.uBLAS /
//  Eigen 的思路补的一个轻量数值模块，命名与代码规范仍遵循本库约定。
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 行主序一维存储（index = row * columns + column），缓存局部性优先；
//  * 值语义、深拷贝：拷贝构造/赋值就是复制元素，没有写时复制；
//  * 越界访问分两档：operator() 不做检查（热路径），At() 检查并抛异常；
//  * 元素类型由 ScalarTraits<T> 描述，因此 Matrix 同时接受
//    float/double/long double、BigInt、BigFloat、FixedBigInt、Rational<T>、
//    Decimal：
//      - Determinant(T) 对"可除标量"走带部分主元的高斯消元；
//        对整数环（int / long long / BigInt）走 Bareiss 无除法消元，
//        结果是精确整数，不经过任何浮点；
//      - Rank() 对精确环走"交叉相乘消元"（只用乘减，不做除法），
//        避免 Bareiss 的整除前提；对可除标量仍用相对容差消元；
//      - Inverse / Solve 需要除法落在同一类型内，只对 DivisionScalar
//        开放；整数矩阵请用 Rational<T>（精确）或 BigFloat（高精度）承载；
//  * 奇异矩阵：Inverse/Solve 抛 InvalidOperationException，
//    同时提供 TryInverse/TrySolve 的布尔版本。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "ScalarTraits.h"

#include <cmath>
#include <initializer_list>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Mathematics
{
    /// <summary>稠密矩阵（行主序，值语义）。</summary>
    /// <typeparam name="T">元素类型；线性代数运算要求浮点类型。</typeparam>
    template <typename T>
    class Matrix
    {
    public:
        /// <summary>元素类型。</summary>
        using ValueType = T;

    private:
        /// <summary>行数。</summary>
        SizeType rowCount = 0;
        /// <summary>列数。</summary>
        SizeType columnCount = 0;
        /// <summary>行主序元素存储。</summary>
        Collections::List<T> elements;

        /// <summary>绝对值（经 ScalarTraits，支持大数与有理数）。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T Magnitude(const T& value) noexcept
        {
            return ScalarTraits<T>::Abs(value);
        }

        /// <summary>要求当前矩阵为方阵且非空。</summary>
        /// <param name="operation">用于报错的操作名。</param>
        void RequireSquare(const char* operation) const
        {
            if (rowCount == 0 || rowCount != columnCount)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(operation);
            }
        }

        /// <summary>要求两个矩阵形状相同。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <param name="operation">用于报错的操作名。</param>
        void RequireSameShape(const Matrix& other, const char* operation) const
        {
            if (rowCount != other.rowCount || columnCount != other.columnCount)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(operation);
            }
        }

        /// <summary>交换两行（带部分主元的高斯消元要用）。</summary>
        /// <param name="first">第一行下标。</param>
        /// <param name="second">第二行下标。</param>
        void SwapRows(SizeType first, SizeType second) noexcept
        {
            if (first == second) { return; }
            for (SizeType column = 0; column < columnCount; ++column)
            {
                std::swap(elements[first * columnCount + column],
                          elements[second * columnCount + column]);
            }
        }

        /// <summary>
        /// 对 [A | RHS] 形式的增广矩阵做带部分主元的高斯-约当消元，
        /// 把前 <c>rowCount</c> 列化为单位阵。奇异时返回 false。
        /// </summary>
        /// <param name="work">增广矩阵（就地修改）。</param>
        /// <param name="tolerance">主元绝对值下限。</param>
        /// <returns>是否成功消元。</returns>
        static bool Eliminate(Matrix& work, const T& tolerance) noexcept
        {
            const SizeType n = work.rowCount;
            const SizeType width = work.columnCount;
            for (SizeType column = 0; column < n; ++column)
            {
                SizeType pivot = column;
                T best = Magnitude(work(column, column));
                for (SizeType row = column + 1; row < n; ++row)
                {
                    const T candidate = Magnitude(work(row, column));
                    if (candidate > best)
                    {
                        best = candidate;
                        pivot = row;
                    }
                }
                if (best <= tolerance) { return false; }
                if (pivot != column) { work.SwapRows(pivot, column); }

                const T diagonal = work(column, column);
                for (SizeType c = 0; c < width; ++c)
                {
                    work(column, c) = work(column, c) / diagonal;
                }
                for (SizeType row = 0; row < n; ++row)
                {
                    if (row == column) { continue; }
                    const T factor = work(row, column);
                    if (factor == T(0)) { continue; }
                    for (SizeType c = 0; c < width; ++c)
                    {
                        work(row, c) = work(row, c) - factor * work(column, c);
                    }
                }
            }
            return true;
        }

    public:
        /// <summary>构造 0×0 空矩阵。</summary>
        Matrix() noexcept = default;

        /// <summary>构造 rows×columns 的零矩阵。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        explicit Matrix(SizeType rows, SizeType columns)
            : rowCount(rows)
            , columnCount(columns)
            , elements(rows * columns)
        {}

        /// <summary>构造 rows×columns 并用同一个值填满。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="fill">填充值。</param>
        Matrix(SizeType rows, SizeType columns, const T& fill)
            : rowCount(rows)
            , columnCount(columns)
            , elements(rows * columns, fill)
        {}

        /// <summary>由嵌套初始化列表构造（每一行长度必须一致）。</summary>
        /// <param name="rows">行列表。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Matrix FromRows(std::initializer_list<std::initializer_list<T>> rows)
        {
            const SizeType height = static_cast<SizeType>(rows.size());
            SizeType width = 0;
            bool first = true;
            for (const auto& row : rows)
            {
                const SizeType current = static_cast<SizeType>(row.size());
                if (first)
                {
                    width = current;
                    first = false;
                }
                else if (current != width)
                {
                    Runtime::ThrowHelpers::ThrowArgument("Matrix rows must have equal length.", "rows");
                }
            }
            Matrix result(height, width);
            SizeType r = 0;
            for (const auto& row : rows)
            {
                SizeType c = 0;
                for (const T& value : row)
                {
                    result.elements[r * width + c] = value;
                    ++c;
                }
                ++r;
            }
            return result;
        }

        /// <summary>全零矩阵。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Matrix Zero(SizeType rows, SizeType columns)
        {
            return Matrix(rows, columns);
        }

        /// <summary>n×n 单位矩阵。</summary>
        /// <param name="n">阶数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Matrix Identity(SizeType n)
        {
            Matrix result(n, n);
            for (SizeType i = 0; i < n; ++i)
            {
                result.elements[i * n + i] = ScalarTraits<T>::One();
            }
            return result;
        }

        /// <summary>行数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType RowCount() const noexcept { return rowCount; }

        /// <summary>列数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept { return columnCount; }

        /// <summary>元素总数（行 × 列）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elements.Count(); }

        /// <summary>是否为空矩阵。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elements.Count() == 0; }

        /// <summary>是否为方阵。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsSquare() const noexcept { return rowCount != 0 && rowCount == columnCount; }

        /// <summary>行主序底层的可写指针。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Data() noexcept { return elements.Data(); }

        /// <summary>行主序底层的只读指针。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Data() const noexcept { return elements.Data(); }

        /// <summary>无检查的元素访问（热路径用）。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& operator()(SizeType row, SizeType column) noexcept
        {
            return elements[row * columnCount + column];
        }

        /// <summary>无检查的元素访问（const）。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] const T& operator()(SizeType row, SizeType column) const noexcept
        {
            return elements[row * columnCount + column];
        }

        /// <summary>带检查的元素访问，越界抛 ArgumentOutOfRangeException。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& At(SizeType row, SizeType column)
        {
            if (row >= rowCount || column >= columnCount)
            {
                Runtime::ThrowHelpers::ThrowIndexOutOfRange();
            }
            return elements[row * columnCount + column];
        }

        /// <summary>带检查的元素访问（const）。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] const T& At(SizeType row, SizeType column) const
        {
            if (row >= rowCount || column >= columnCount)
            {
                Runtime::ThrowHelpers::ThrowIndexOutOfRange();
            }
            return elements[row * columnCount + column];
        }

        /// <summary>清空为 0×0。</summary>
        void Clear() noexcept
        {
            rowCount = 0;
            columnCount = 0;
            elements.Clear();
        }

        /// <summary>重新设为 rows×columns 的零矩阵。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        void Reset(SizeType rows, SizeType columns)
        {
            rowCount = rows;
            columnCount = columns;
            elements.Clear();
            elements.Resize(rows * columns);
        }

        /// <summary>逐元素相加（形状必须相同）。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Matrix& operator+=(const Matrix& other)
        {
            RequireSameShape(other, "Matrix shapes must match for addition.");
            for (SizeType i = 0; i < elements.Count(); ++i)
            {
                elements[i] = elements[i] + other.elements[i];
            }
            return *this;
        }

        /// <summary>逐元素相减（形状必须相同）。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Matrix& operator-=(const Matrix& other)
        {
            RequireSameShape(other, "Matrix shapes must match for subtraction.");
            for (SizeType i = 0; i < elements.Count(); ++i)
            {
                elements[i] = elements[i] - other.elements[i];
            }
            return *this;
        }

        /// <summary>所有元素乘同一个标量。</summary>
        /// <param name="scalar">标量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Matrix& operator*=(const T& scalar)
        {
            for (SizeType i = 0; i < elements.Count(); ++i)
            {
                elements[i] = elements[i] * scalar;
            }
            return *this;
        }

        /// <summary>所有元素除以同一个标量（浮点矩阵专用）。</summary>
        /// <param name="scalar">标量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Matrix& operator/=(const T& scalar)
        {
            for (SizeType i = 0; i < elements.Count(); ++i)
            {
                elements[i] = elements[i] / scalar;
            }
            return *this;
        }

        /// <summary>逐元素加法。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>新矩阵。</returns>
        [[nodiscard]] Matrix operator+(const Matrix& other) const
        {
            Matrix result = *this;
            result += other;
            return result;
        }

        /// <summary>逐元素减法。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>新矩阵。</returns>
        [[nodiscard]] Matrix operator-(const Matrix& other) const
        {
            Matrix result = *this;
            result -= other;
            return result;
        }

        /// <summary>标量乘法。</summary>
        /// <param name="scalar">标量。</param>
        /// <returns>新矩阵。</returns>
        [[nodiscard]] Matrix operator*(const T& scalar) const
        {
            Matrix result = *this;
            result *= scalar;
            return result;
        }

        /// <summary>标量除法。</summary>
        /// <param name="scalar">标量。</param>
        /// <returns>新矩阵。</returns>
        [[nodiscard]] Matrix operator/(const T& scalar) const
        {
            Matrix result = *this;
            result /= scalar;
            return result;
        }

        /// <summary>矩阵乘法（左列数必须等于右行数）。</summary>
        /// <param name="other">右矩阵。</param>
        /// <returns>新矩阵。</returns>
        [[nodiscard]] Matrix operator*(const Matrix& other) const
        {
            if (columnCount != other.rowCount)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "Matrix multiplication requires matching inner dimensions.");
            }
            Matrix result(rowCount, other.columnCount);
            for (SizeType row = 0; row < rowCount; ++row)
            {
                for (SizeType k = 0; k < columnCount; ++k)
                {
                    const T left = elements[row * columnCount + k];
                    if (left == T(0)) { continue; }
                    for (SizeType column = 0; column < other.columnCount; ++column)
                    {
                        result.elements[row * other.columnCount + column] =
                            result.elements[row * other.columnCount + column] +
                            left * other.elements[k * other.columnCount + column];
                    }
                }
            }
            return result;
        }

        /// <summary>转置。</summary>
        /// <returns>列数与行数互换的新矩阵。</returns>
        [[nodiscard]] Matrix Transpose() const
        {
            Matrix result(columnCount, rowCount);
            for (SizeType row = 0; row < rowCount; ++row)
            {
                for (SizeType column = 0; column < columnCount; ++column)
                {
                    result.elements[column * rowCount + row] = elements[row * columnCount + column];
                }
            }
            return result;
        }

        /// <summary>迹（对角线元素之和，要求方阵）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Trace() const
        {
            RequireSquare("Trace requires a square matrix.");
            T total = T(0);
            for (SizeType i = 0; i < rowCount; ++i)
            {
                total = total + elements[i * columnCount + i];
            }
            return total;
        }

        /// <summary>绝对值最大的元素（用于尺度/收敛判定）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T MaxAbs() const noexcept
        {
            T best = T(0);
            const SizeType elementsCount = elements.Count();
            for (SizeType i = 0; i < elementsCount; ++i)
            {
                const T candidate = Magnitude(elements[i]);
                if (candidate > best) { best = candidate; }
            }
            return best;
        }

        /// <summary>Frobenius 范数（元素平方和开方）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T FrobeniusNorm() const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "FrobeniusNorm needs a scalar type closed under division "
                          "(float, BigFloat, Rational or Decimal).");
            T total = ScalarTraits<T>::Zero();
            const SizeType elementsCount = elements.Count();
            for (SizeType i = 0; i < elementsCount; ++i)
            {
                total = total + elements[i] * elements[i];
            }
            return ScalarTraits<T>::Sqrt(total);
        }

        /// <summary>
        /// 行列式。可除标量走带部分主元的高斯消元；
        /// 整数环（int / long long / BigInt）走 Bareiss 无除法消元，
        /// 结果精确，不引入任何浮点误差。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Determinant() const
        {
            static_assert(ScalarTraits<T>::IsNumeric,
                          "Determinant requires a numeric scalar type.");
            RequireSquare("Determinant requires a square matrix.");
            const SizeType n = rowCount;
            Matrix work = *this;

            if constexpr (ScalarTraits<T>::SupportsDivision)
            {
                T result = ScalarTraits<T>::One();
                for (SizeType column = 0; column < n; ++column)
                {
                    SizeType pivot = column;
                    T best = Magnitude(work(column, column));
                    for (SizeType row = column + 1; row < n; ++row)
                    {
                        const T candidate = Magnitude(work(row, column));
                        if (candidate > best)
                        {
                            best = candidate;
                            pivot = row;
                        }
                    }
                    if (ScalarTraits<T>::IsZero(best)) { return ScalarTraits<T>::Zero(); }
                    if (pivot != column)
                    {
                        work.SwapRows(pivot, column);
                        result = ScalarTraits<T>::Zero() - result;
                    }
                    const T diagonal = work(column, column);
                    result = result * diagonal;
                    for (SizeType row = column + 1; row < n; ++row)
                    {
                        const T factor = work(row, column) / diagonal;
                        if (ScalarTraits<T>::IsZero(factor)) { continue; }
                        for (SizeType c = column; c < n; ++c)
                        {
                            work(row, c) = work(row, c) - factor * work(column, c);
                        }
                    }
                }
                return result;
            }
            else
            {
                // Bareiss：每次消元除以"上一个主元"，在整环中整除，
                // 中间量规模被压到与行列式同阶。
                T previous = ScalarTraits<T>::One();
                T sign = ScalarTraits<T>::One();
                for (SizeType k = 0; k + 1 < n; ++k)
                {
                    SizeType pivot = k;
                    while (pivot < n && ScalarTraits<T>::IsZero(work(pivot, k))) { ++pivot; }
                    if (pivot == n) { return ScalarTraits<T>::Zero(); }
                    if (pivot != k)
                    {
                        work.SwapRows(pivot, k);
                        sign = ScalarTraits<T>::Zero() - sign;
                    }
                    for (SizeType row = k + 1; row < n; ++row)
                    {
                        for (SizeType column = k + 1; column < n; ++column)
                        {
                            work(row, column) =
                                (work(row, column) * work(k, k) -
                                 work(row, k) * work(k, column)) / previous;
                        }
                    }
                    previous = work(k, k);
                }
                return sign * work(n - 1, n - 1);
            }
        }

        /// <summary>
        /// 矩阵的秩。可除标量用相对容差消元；精确环用交叉相乘消元
        /// （只做乘减，不做除法，因此不依赖 Bareiss 的整除前提）。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Rank() const
        {
            static_assert(ScalarTraits<T>::IsNumeric,
                          "Rank requires a numeric scalar type.");
            if (IsEmpty()) { return 0; }
            Matrix work = *this;

            if constexpr (ScalarTraits<T>::SupportsDivision)
            {
                const SizeType toleranceScale = rowCount > columnCount ? rowCount : columnCount;
                // 纯相对尺度：不再用 max(maxAbs, 1) 夹下界。
                // 夹下界会让元素量级都小于 1 的矩阵退化成绝对判据，
                // 于是 1e-18*I（条件数为 1）被判成秩 0。
                const T scale = work.MaxAbs();
                const T tolerance = ScalarTraits<T>::Epsilon() * scale *
                                    ScalarTraits<T>::FromSize(toleranceScale);

                SizeType rank = 0;
                for (SizeType column = 0; column < columnCount && rank < rowCount; ++column)
                {
                    SizeType pivot = rank;
                    T best = Magnitude(work(pivot, column));
                    for (SizeType row = rank + 1; row < rowCount; ++row)
                    {
                        const T candidate = Magnitude(work(row, column));
                        if (candidate > best)
                        {
                            best = candidate;
                            pivot = row;
                        }
                    }
                    if (best <= tolerance) { continue; }
                    if (pivot != rank) { work.SwapRows(pivot, rank); }
                    const T diagonal = work(rank, column);
                    for (SizeType row = rank + 1; row < rowCount; ++row)
                    {
                        const T factor = work(row, column) / diagonal;
                        if (ScalarTraits<T>::IsZero(factor)) { continue; }
                        for (SizeType c = column; c < columnCount; ++c)
                        {
                            work(row, c) = work(row, c) - factor * work(rank, c);
                        }
                    }
                    ++rank;
                }
                return rank;
            }
            else
            {
                SizeType rank = 0;
                for (SizeType column = 0; column < columnCount && rank < rowCount; ++column)
                {
                    SizeType pivot = rank;
                    while (pivot < rowCount && ScalarTraits<T>::IsZero(work(pivot, column)))
                    {
                        ++pivot;
                    }
                    if (pivot == rowCount) { continue; }
                    if (pivot != rank) { work.SwapRows(pivot, rank); }
                    for (SizeType row = rank + 1; row < rowCount; ++row)
                    {
                        const T factor = work(row, column);
                        if (ScalarTraits<T>::IsZero(factor)) { continue; }
                        // 行缩放不改变秩：消去第 column 列而不做除法
                        for (SizeType c = column; c < columnCount; ++c)
                        {
                            work(row, c) = work(row, c) * work(rank, column) -
                                           work(rank, c) * factor;
                        }
                    }
                    ++rank;
                }
                return rank;
            }
        }

        /// <summary>求逆；奇异时返回 false 且不改写 <paramref name="result"/>。</summary>
        /// <param name="result">输出：逆矩阵。</param>
        /// <returns>是否可逆。</returns>
        [[nodiscard]] bool TryInverse(Matrix& result) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "TryInverse needs a scalar type closed under division; "
                          "use Rational<T> or BigFloat for exact/high-precision work.");
            RequireSquare("Inverse requires a square matrix.");
            const SizeType n = rowCount;
            Matrix work(n, n * 2);
            for (SizeType row = 0; row < n; ++row)
            {
                for (SizeType column = 0; column < n; ++column)
                {
                    work(row, column) = elements[row * columnCount + column];
                }
                work(row, n + row) = ScalarTraits<T>::One();
            }
            // 奇异判据必须**相对于矩阵自身的量级**。早期实现用
            //   scale = max(maxAbs, 1)
            // 这个下限 1 会让整体很小的良态矩阵被误判为奇异：
            // TryInverse([[1e-18]]) 的主元是 1e-18，而容差是 eps·1·1 ≈ 2.2e-16，
            // 于是返回 false —— 但该矩阵条件数为 1，逆就是 1e18 且可精确表示。
            // 改为纯相对判据（maxAbs 为 0 时矩阵必然奇异，容差取 0 也安全）。
            const T magnitude = MaxAbs();
            const T tolerance = ScalarTraits<T>::Epsilon() * magnitude *
                                ScalarTraits<T>::FromSize(n);
            if (!Eliminate(work, tolerance)) { return false; }

            Matrix inverse(n, n);
            for (SizeType row = 0; row < n; ++row)
            {
                for (SizeType column = 0; column < n; ++column)
                {
                    inverse.elements[row * n + column] = work(row, n + column);
                }
            }
            result = std::move(inverse);
            return true;
        }

        /// <summary>求逆；奇异时抛 InvalidOperationException。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Matrix Inverse() const
        {
            Matrix result;
            if (!TryInverse(result))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Matrix is singular and cannot be inverted.");
            }
            return result;
        }

        /// <summary>解 A·x = b（b 为 n×1 列向量）；奇异时返回 false。</summary>
        /// <param name="rightHandSide">右端项，必须是 n×1。</param>
        /// <param name="result">输出：解向量（n×1）。</param>
        /// <returns>是否求解成功。</returns>
        [[nodiscard]] bool TrySolve(const Matrix& rightHandSide, Matrix& result) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "TrySolve needs a scalar type closed under division; "
                          "use Rational<T> or BigFloat for exact/high-precision work.");
            RequireSquare("Solve requires a square matrix.");
            if (rightHandSide.rowCount != rowCount || rightHandSide.columnCount != 1)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Right-hand side must be a column vector with the same row count.",
                    "rightHandSide");
            }
            const SizeType n = rowCount;
            Matrix work(n, n + 1);
            for (SizeType row = 0; row < n; ++row)
            {
                for (SizeType column = 0; column < n; ++column)
                {
                    work(row, column) = elements[row * columnCount + column];
                }
                work(row, n) = rightHandSide.elements[row];
            }
            // 同 Rank：纯相对尺度，与 TryInverse 保持一致。
            const T scale = MaxAbs();
            const T tolerance = ScalarTraits<T>::Epsilon() * scale *
                                ScalarTraits<T>::FromSize(n);
            if (!Eliminate(work, tolerance)) { return false; }

            Matrix solution(n, 1);
            for (SizeType row = 0; row < n; ++row)
            {
                solution.elements[row] = work(row, n);
            }
            result = std::move(solution);
            return true;
        }

        /// <summary>解 A·x = b；奇异时抛 InvalidOperationException。</summary>
        /// <param name="rightHandSide">右端项，必须是 n×1。</param>
        /// <returns>解向量。</returns>
        [[nodiscard]] Matrix Solve(const Matrix& rightHandSide) const
        {
            Matrix result;
            if (!TrySolve(rightHandSide, result))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Matrix is singular; system has no unique solution.");
            }
            return result;
        }

        /// <summary>按绝对容差逐元素比较。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <param name="tolerance">允许的最大绝对误差。</param>
        /// <returns>全部元素都在容差内时为 true。</returns>
        [[nodiscard]] bool ApproximatelyEquals(const Matrix& other, const T& tolerance) const noexcept
        {
            if (rowCount != other.rowCount || columnCount != other.columnCount) { return false; }
            const SizeType elementsCount = elements.Count();
            for (SizeType i = 0; i < elementsCount; ++i)
            {
                const T difference = elements[i] - other.elements[i];
                if (Magnitude(difference) > tolerance) { return false; }
            }
            return true;
        }

        /// <summary>精确相等（逐元素 ==）。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator==(const Matrix& other) const noexcept
        {
            if (rowCount != other.rowCount || columnCount != other.columnCount) { return false; }
            const SizeType elementsCount = elements.Count();
            for (SizeType i = 0; i < elementsCount; ++i)
            {
                if (!(elements[i] == other.elements[i])) { return false; }
            }
            return true;
        }

        /// <summary>精确不等。</summary>
        /// <param name="other">另一个矩阵。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator!=(const Matrix& other) const noexcept
        {
            return !(*this == other);
        }
    };
}  // namespace ASL::Mathematics
