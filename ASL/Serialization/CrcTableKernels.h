// ASL/Serialization/CrcTableKernels.h
// 查表驱动 CRC 计算内核
#ifndef ASL_SERIALIZATION_CRCTABLEKERNELS_H
#define ASL_SERIALIZATION_CRCTABLEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>查表驱动 CRC 计算内核内核。</summary>
    class CrcTableKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CrcTableKernels() = delete;
        /// <summary>生成 256 项标准 CRC 查表。</summary>
        /// <param name="table">输出 256 项表。</param>
        /// <param name="polynomial">反射多项式。</param>
        /// <returns>无返回值。</returns>
        static void MakeTable(UInt32* table, UInt32 polynomial) noexcept
        {
            for (UInt32 i = 0; i < 256u; ++i)
            {
                UInt32 c = i;
                for (SizeType bit = 0; bit < 8; ++bit)
                {
                    c = ((c & 1u) != 0u) ? ((c >> 1) ^ polynomial) : (c >> 1);
                }
                table[i] = c;
            }
        }
        /// <summary>计算 CRC32 校验值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="table">CRC 查表。</param>
        /// <returns>校验值。</returns>
        [[nodiscard]] static UInt32 Compute(const UInt8* data, SizeType length, const UInt32* table) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
            }
            return crc ^ 0xFFFFFFFFu;
        }
        /// <summary>以未取反的中间 CRC 状态继续累算。</summary>
        /// <param name="crc">中间状态。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="table">CRC 查表。</param>
        /// <returns>新中间状态。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 crc, const UInt8* data, SizeType length, const UInt32* table) noexcept
        {
            for (SizeType i = 0; i < length; ++i)
            {
                crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
            }
            return crc;
        }
    };
}
#endif  // ASL_SERIALIZATION_CRCTABLEKERNELS_H
