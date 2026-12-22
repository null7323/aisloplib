// ASL/Formats/Hdf5Signature.h
// HDF5 文件签名与超块尺寸字段
#ifndef ASL_FORMATS_HDF5SIGNATURE_H
#define ASL_FORMATS_HDF5SIGNATURE_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>HDF5 签名与超块字段。</summary>
    struct Hdf5SignatureInfo
    {
        /// <summary>超块版本号。</summary>
        UInt8 SuperblockVersion = 0;
        /// <summary>偏移字段字节数。</summary>
        UInt8 OffsetSize = 0;
        /// <summary>长度字段字节数。</summary>
        UInt8 LengthSize = 0;
        /// <summary>签名与超块是否都有效。</summary>
        bool IsValid = false;
    };

    /// <summary>HDF5 签名解析器。</summary>
    /// <remarks>
    /// 文件以 8 字节签名 0x89 HDF 回车 换行 0x1A 换行 开头，紧随超块：
    /// 第 8 字节是超块版本，第 13、14 字节分别是偏移与长度字段的字节数。
    /// </remarks>
    class Hdf5Signature final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Hdf5Signature() = delete;
        /// <summary>解析签名与超块字段。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>签名匹配且缓冲足够时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Hdf5SignatureInfo& info)
        {
            if (!IsSignature(data, length) || length < 15) { return false; }
            Hdf5SignatureInfo result;
            result.SuperblockVersion = data[8];
            result.OffsetSize = data[13];
            result.LengthSize = data[14];
            result.IsValid = result.SuperblockVersion < 4;
            info = result;
            return true;
        }
        /// <summary>判断 8 字节签名是否匹配。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>签名一致时返回 true。</returns>
        [[nodiscard]] static bool IsSignature(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            const Byte magic[8] = {0x89, 'H', 'D', 'F', 0x0D, 0x0A, 0x1A, 0x0A};
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != magic[index]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_HDF5SIGNATURE_H
