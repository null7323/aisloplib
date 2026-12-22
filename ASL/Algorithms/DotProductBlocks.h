// ASL/Algorithms/DotProductBlocks.h
// 分块点积
#ifndef ASL_ALGORITHMS_DOTPRODUCTBLOCKS_H
#define ASL_ALGORITHMS_DOTPRODUCTBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 64 字节分块求两个向量的点积。</summary>
    /// <remarks>
    /// 每处理完一个分块就把中间和写回累加器，编译器的自动向量化更容易
    /// 在块边界处展开，长向量上的吞吐比单循环更高。
    /// 整数版本用 64 位累加，两个 Int32 相乘不会溢出。
    /// </remarks>
    class DotProductBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DotProductBlocks() = delete;
        /// <summary>求 32 位整数向量的点积。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>点积；参数非法时返回 0。</returns>
        [[nodiscard]] static Int64 Apply(const Int32* left, const Int32* right,
                                        SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType block = BlockSizeFor(sizeof(Int32));
            Int64 total = 0;
            for (SizeType start = 0; start < count; start += block)
            {
                const SizeType stop = start + block < count ? start + block : count;
                Int64 partial = 0;
                for (SizeType index = start; index < stop; ++index)
                {
                    partial += static_cast<Int64>(left[index]) *
                               static_cast<Int64>(right[index]);
                }
                total += partial;
            }
            return total;
        }
        /// <summary>求 32 位浮点向量的点积。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>点积；参数非法时返回 0。</returns>
        [[nodiscard]] static Float64 Float(const Float32* left, const Float32* right,
                                          SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0; }
            const SizeType block = BlockSizeFor(sizeof(Float32));
            Float64 total = 0.0;
            for (SizeType start = 0; start < count; start += block)
            {
                const SizeType stop = start + block < count ? start + block : count;
                Float64 partial = 0.0;
                for (SizeType index = start; index < stop; ++index)
                {
                    partial += static_cast<Float64>(left[index]) *
                               static_cast<Float64>(right[index]);
                }
                total += partial;
            }
            return total;
        }
        /// <summary>求一个 64 字节分块能容纳的元素个数。</summary>
        /// <param name="elementBytes">单个元素的字节数。</param>
        /// <returns>元素个数；字节数为 0 时返回 1。</returns>
        [[nodiscard]] static SizeType BlockSizeFor(SizeType elementBytes) noexcept
        {
            if (elementBytes == 0) { return 1; }
            const SizeType elements = (64 + elementBytes - 1) / elementBytes;
            return elements == 0 ? 1 : elements;
        }
    };
}
#endif  // ASL_ALGORITHMS_DOTPRODUCTBLOCKS_H
