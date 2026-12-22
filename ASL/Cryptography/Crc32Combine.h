// ASL/Cryptography/Crc32Combine.h
// CRC-32 拼接（GF(2) 矩阵幂）
#ifndef ASL_CRYPTOGRAPHY_CRC32COMBINE_H
#define ASL_CRYPTOGRAPHY_CRC32COMBINE_H
#include "../Core/Types.h"
namespace ASL::Cryptography
{
    /// <summary>CRC-32（IEEE 反射多项式）拼接。</summary>
    /// <remarks>
    /// combine(crc1, crc2, len2) 等价于把两段数据连起来算一次 CRC，
    /// 因此分块并行计算后可以低成本合并，不必重新扫描数据。
    /// </remarks>
    class Crc32Combine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc32Combine() = delete;
        /// <summary>计算一段数据的 CRC-32。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="initial">初始值（首段用 0）。</param>
        /// <returns>CRC-32 值。</returns>
        [[nodiscard]] static UInt32 Compute(const Byte* data, SizeType count, UInt32 initial = 0) noexcept
        {
            UInt32 crc = initial ^ 0xFFFFFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                    }
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }
        /// <summary>拼接两段 CRC。</summary>
        /// <param name="first">前一段的 CRC。</param>
        /// <param name="second">后一段的 CRC。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>拼接后的 CRC。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second, UInt64 secondLength) noexcept
        {
            if (secondLength == 0) { return first; }
            UInt32 low[32] = {};
            UInt32 high[32] = {};
            // low 为"零字节应用 1 次"的转移矩阵 F；high 依次保存 F 的偶次幂。
            low[0] = 0xEDB88320u;
            UInt32 row = 1;
            for (int i = 1; i < 32; ++i)
            {
                low[i] = row;
                row <<= 1;
            }
            Square(low, high);
            Square(high, low);
            UInt64 remaining = secondLength;
            do
            {
                Square(low, high);
                if ((remaining & 1ull) != 0) { first = Times(high, first); }
                remaining >>= 1;
                if (remaining == 0) { break; }
                Square(high, low);
                if ((remaining & 1ull) != 0) { first = Times(low, first); }
                remaining >>= 1;
            } while (remaining != 0);
            return first ^ second;
        }
    private:
        /// <summary>GF(2) 向量乘矩阵。</summary>
        /// <param name="matrix">32 阶矩阵（按列存）。</param>
        /// <param name="vector">向量。</param>
        /// <returns>乘结果。</returns>
        [[nodiscard]] static UInt32 Times(const UInt32* matrix, UInt32 vector) noexcept
        {
            UInt32 result = 0;
            for (int i = 0; vector != 0; ++i, vector >>= 1)
            {
                if ((vector & 1u) != 0) { result ^= matrix[i]; }
            }
            return result;
        }
        /// <summary>矩阵平方：square = matrix 自身的 GF(2) 乘方。</summary>
        /// <param name="matrix">输入矩阵。</param>
        /// <param name="square">输出矩阵。</param>
        static void Square(const UInt32* matrix, UInt32* square) noexcept
        {
            for (int i = 0; i < 32; ++i) { square[i] = Times(matrix, matrix[i]); }
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_CRC32COMBINE_H
