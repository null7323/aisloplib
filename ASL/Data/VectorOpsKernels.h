// ASL/Data/VectorOpsKernels.h
// 向量逐元素运算内核
#ifndef ASL_DATA_VECTOROPSKERNELS_H
#define ASL_DATA_VECTOROPSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>向量逐元素运算内核工具。</summary>
    class VectorOpsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VectorOpsKernels() = delete;
        /// <summary>向量逐元素饱和加。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出向量。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Add(const Int32* left, const Int32* right, SizeType count,
                            Int32* output) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = Clamp(static_cast<Int64>(left[i]) + right[i]);
            }
            return count;
        }
        /// <summary>向量逐元素饱和减。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出向量。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Sub(const Int32* left, const Int32* right, SizeType count,
                            Int32* output) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = Clamp(static_cast<Int64>(left[i]) - right[i]);
            }
            return count;
        }
        /// <summary>向量逐元素饱和乘。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出向量。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Mul(const Int32* left, const Int32* right, SizeType count,
                            Int32* output) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = Clamp(static_cast<Int64>(left[i]) * right[i]);
            }
            return count;
        }
        /// <summary>计算两个向量的点积（64 位累加）。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>点积；参数非法返回 0。</returns>
        [[nodiscard]] static Int64 Dot(const Int32* left, const Int32* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i) { total += static_cast<Int64>(left[i]) * right[i]; }
            return total;
        }
        /// <summary>把向量填充为指定值。</summary>
        /// <param name="data">向量。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">填充值。</param>
        /// <returns>写入元素个数。</returns>
        static SizeType Fill(Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { data[i] = value; }
            return count;
        }
    private:
        /// <summary>把 64 位值饱和到 Int32。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>饱和结果。</returns>
        [[nodiscard]] static Int32 Clamp(Int64 value) noexcept
        {
            if (value > 2147483647ll) { return 2147483647; }
            if (value < -2147483648ll) { return static_cast<Int32>(-2147483647ll - 1); }
            return static_cast<Int32>(value);
        }
    };
}
#endif  // ASL_DATA_VECTOROPSKERNELS_H
