// ASL/Formats/S3mModule.h
// Scream Tracker 3 模块头
#ifndef ASL_FORMATS_S3MMODULE_H
#define ASL_FORMATS_S3MMODULE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>S3M 模块头摘要。</summary>
    struct S3mModule
    {
        /// <summary>歌曲标题（28 字节，以 NUL 结尾）。</summary>
        String Title;
        /// <summary>订单表条目数。</summary>
        UInt16 OrderCount = 0;
        /// <summary>乐器个数。</summary>
        UInt16 InstrumentCount = 0;
        /// <summary>模式个数。</summary>
        UInt16 PatternCount = 0;
        /// <summary>初始速度。</summary>
        UInt8 InitialSpeed = 0;
        /// <summary>初始速度（BPM）。</summary>
        UInt8 InitialTempo = 0;
        /// <summary>是否存在 SCRM 魔数。</summary>
        bool HasMagic = false;
    };

    /// <summary>S3M 模块头解析器。</summary>
    /// <remarks>
    /// 96 字节的头部里字段位置固定：28 字节标题、0x20 处的三个 16 位计数、
    /// 0x2C 处的 "SCRM" 魔数、0x31/0x32 的速度与节拍。魔数不在文件开头，
    /// 因此必须按固定偏移检查，不能靠前缀识别。
    /// </remarks>
    class S3mModuleParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        S3mModuleParser() = delete;
        /// <summary>解析模块头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="module">输出头信息。</param>
        /// <returns>命中 SCRM 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, S3mModule& module)
        {
            if (data == nullptr || length < 96) { return false; }
            if (data[0x2C] != 'S' || data[0x2D] != 'C' || data[0x2E] != 'R' ||
                data[0x2F] != 'M')
            {
                return false;
            }
            S3mModule result;
            result.HasMagic = true;
            for (SizeType index = 0; index < 28; ++index)
            {
                if (data[index] == 0) { break; }
                result.Title.PushBack(static_cast<char>(data[index]));
            }
            result.OrderCount = static_cast<UInt16>(data[0x20] | (data[0x21] << 8));
            result.InstrumentCount = static_cast<UInt16>(data[0x22] | (data[0x23] << 8));
            result.PatternCount = static_cast<UInt16>(data[0x24] | (data[0x25] << 8));
            result.InitialSpeed = data[0x31];
            result.InitialTempo = data[0x32];
            module = std::move(result);
            return true;
        }
        /// <summary>判断速度是否被显式设定（0 表示播放时再定）。</summary>
        /// <param name="module">头信息。</param>
        /// <returns>速度非零返回 true。</returns>
        [[nodiscard]] static bool HasExplicitTempo(const S3mModule& module) noexcept
        {
            return module.InitialTempo != 0;
        }
    };
}
#endif  // ASL_FORMATS_S3MMODULE_H
