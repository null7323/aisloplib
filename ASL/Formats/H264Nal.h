// ASL/Formats/H264Nal.h
// H.264 NAL 单元头
#ifndef ASL_FORMATS_H264NAL_H
#define ASL_FORMATS_H264NAL_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>NAL 单元头摘要。</summary>
    struct H264NalHeader
    {
        /// <summary>是否禁止位（应为 0）。</summary>
        bool Forbidden = false;
        /// <summary>nal_ref_idc（0-3）。</summary>
        UInt8 ReferenceIdc = 0;
        /// <summary>NAL 类型（1 非 IDR 片、5 IDR 片、7 SPS、8 PPS 等）。</summary>
        UInt8 Type = 0;
    };

    /// <summary>H.264 解析器。</summary>
    class H264Nal final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        H264Nal() = delete;
        /// <summary>解析 NAL 头（起始码之后）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出头。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseHeader(const Byte* data, SizeType count, H264NalHeader& header) noexcept
        {
            header = H264NalHeader();
            if (data == nullptr || count < 1) { return false; }
            header.Forbidden = (data[0] & 0x80u) != 0;
            header.ReferenceIdc = static_cast<UInt8>((data[0] >> 5) & 0x03u);
            header.Type = static_cast<UInt8>(data[0] & 0x1Fu);
            return !header.Forbidden && header.Type != 0;
        }
        /// <summary>是否为 IDR 片。</summary>
        /// <param name="header">NAL 头。</param>
        /// <returns>IDR 返回 true。</returns>
        [[nodiscard]] static bool IsIdr(const H264NalHeader& header) noexcept
        {
            return header.Type == 5;
        }
        /// <summary>是否为参数集（SPS 7 / PPS 8）。</summary>
        /// <param name="header">NAL 头。</param>
        /// <returns>参数集返回 true。</returns>
        [[nodiscard]] static bool IsParameterSet(const H264NalHeader& header) noexcept
        {
            return header.Type == 7 || header.Type == 8;
        }
        /// <summary>查找 Annex-B 起始码位置。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="from">起始偏移。</param>
        /// <returns>起始码偏移（3 或 4 字节）；未找到返回 count。</returns>
        static SizeType FindStartCode(const Byte* data, SizeType count, SizeType from = 0) noexcept
        {
            if (data == nullptr) { return count; }
            for (SizeType index = from; index + 3 <= count; ++index)
            {
                if (data[index] == 0 && data[index + 1] == 0)
                {
                    if (data[index + 2] == 1) { return index; }
                    if (index + 4 <= count && data[index + 2] == 0 && data[index + 3] == 1)
                    {
                        return index;
                    }
                }
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_H264NAL_H
