// ASL/Buffers/PackBitsFast.h
// 字节序列打包为位
#ifndef ASL_BUFFERS_PACKBITSFAST_H
#define ASL_BUFFERS_PACKBITSFAST_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>把 0/1 字节序列打包成位。</summary>
    /// <remarks>
    /// 每个输入字节只取最低位；按 8 个一组累加，尾部不足一组时补零，
    /// 因此输出长度恒为 (count+7)/8，调用方可以精确分配。
    /// </remarks>
    class PackBitsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PackBitsFast() = delete;
        /// <summary>所需输出字节数。</summary>
        /// <param name="count">输入元素个数。</param>
        /// <returns>(count+7)/8。</returns>
        [[nodiscard]] static SizeType PackedSize(SizeType count) noexcept
        {
            return (count + 7) / 8;
        }
        /// <summary>打包 0/1 序列（低位在前）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出容量（字节）。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType Pack(const Byte* values, SizeType count, Byte* output,
                             SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr) { return 0; }
            const SizeType needed = PackedSize(count);
            if (capacity < needed) { return 0; }
            for (SizeType i = 0; i < needed; ++i) { output[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if ((values[i] & 1u) == 0) { continue; }
                output[i / 8] = static_cast<Byte>(output[i / 8] | (1u << (i % 8)));
            }
            return needed;
        }
        /// <summary>设置指定位。</summary>
        /// <param name="data">位缓冲。</param>
        /// <param name="bytes">缓冲字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>写入成功返回 true。</returns>
        static bool SetBit(Byte* data, SizeType bytes, SizeType index) noexcept
        {
            if (data == nullptr || index / 8 >= bytes) { return false; }
            data[index / 8] = static_cast<Byte>(data[index / 8] | (1u << (index % 8)));
            return true;
        }
        /// <summary>清除指定位。</summary>
        /// <param name="data">位缓冲。</param>
        /// <param name="bytes">缓冲字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>操作成功返回 true。</returns>
        static bool ClearBit(Byte* data, SizeType bytes, SizeType index) noexcept
        {
            if (data == nullptr || index / 8 >= bytes) { return false; }
            data[index / 8] = static_cast<Byte>(data[index / 8] & ~(1u << (index % 8)));
            return true;
        }
        /// <summary>读取指定位。</summary>
        /// <param name="data">位缓冲。</param>
        /// <param name="bytes">缓冲字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>0 或 1；越界返回 0。</returns>
        [[nodiscard]] static Byte TestBit(const Byte* data, SizeType bytes, SizeType index) noexcept
        {
            if (data == nullptr || index / 8 >= bytes) { return 0; }
            return static_cast<Byte>((data[index / 8] >> (index % 8)) & 1u);
        }
    };
}
#endif  // ASL_BUFFERS_PACKBITSFAST_H
