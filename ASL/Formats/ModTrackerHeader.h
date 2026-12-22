// ASL/Formats/ModTrackerHeader.h
// ProTracker MOD 模块头
#ifndef ASL_FORMATS_MODTRACKERHEADER_H
#define ASL_FORMATS_MODTRACKERHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MOD 模块头摘要。</summary>
    struct ModTrackerHeader
    {
        /// <summary>模块标题（20 字节，去掉尾部 NUL）。</summary>
        String Title;
        /// <summary>歌曲长度（订单表条目数）。</summary>
        UInt8 SongLength = 0;
        /// <summary>重复起始位置。</summary>
        UInt8 RestartPosition = 0;
        /// <summary>签名（M.K.、4CHN、FLT4 ...）。</summary>
        String Signature;
        /// <summary>位数最多的模式序号加一，即模式个数。</summary>
        SizeType PatternCount = 0;
        /// <summary>长度非零的采样个数。</summary>
        SizeType SampleCount = 0;
    };

    /// <summary>MOD 模块头解析器。</summary>
    /// <remarks>
    /// 1084 字节的固定布局：20 字节标题、31 个 30 字节的采样定义、
    /// 1 字节歌曲长度、1 字节重复位置、128 字节订单表、4 字节签名。
    /// 模式个数由订单表里的最大值推出（订单表项是模式序号），
    /// 采样个数按"采样长度非零"统计，因为 31 个槽位常常没填满。
    /// </remarks>
    class ModTrackerHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModTrackerHeaderParser() = delete;
        /// <summary>解析 MOD 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ModTrackerHeader& header)
        {
            if (data == nullptr || length < 1084) { return false; }
            ModTrackerHeader result;
            for (SizeType index = 0; index < 20; ++index)
            {
                if (data[index] == 0) { break; }
                result.Title.PushBack(static_cast<char>(data[index]));
            }
            for (SizeType sample = 0; sample < 31; ++sample)
            {
                const SizeType base = 20 + sample * 30;
                const UInt16 words = static_cast<UInt16>((static_cast<UInt16>(data[base + 22]) << 8) |
                                                        data[base + 23]);
                if (words != 0) { ++result.SampleCount; }
            }
            result.SongLength = data[950];
            result.RestartPosition = data[951];
            UInt8 highest = 0;
            for (SizeType index = 0; index < 128; ++index)
            {
                const UInt8 pattern = data[952 + index];
                if (pattern > highest) { highest = pattern; }
            }
            result.PatternCount = static_cast<SizeType>(highest) + 1u;
            for (SizeType index = 0; index < 4; ++index)
            {
                result.Signature.PushBack(static_cast<char>(data[1080 + index]));
            }
            header = std::move(result);
            return true;
        }
        /// <summary>判断签名是否为已知扩展格式。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>签名非空返回 true。</returns>
        [[nodiscard]] static bool HasSignature(const ModTrackerHeader& header) noexcept
        {
            return header.Signature.Length() == 4;
        }
    };
}
#endif  // ASL_FORMATS_MODTRACKERHEADER_H
