// ASL/Formats/ItModule.h
// Impulse Tracker 模块头部
#ifndef ASL_FORMATS_ITMODULE_H
#define ASL_FORMATS_ITMODULE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>IT 模块头部字段。</summary>
    struct ItModuleInfo
    {
        /// <summary>歌曲名（26 字节定长，遇 NUL 截断）。</summary>
        String SongName;
        /// <summary>订单表条目数（模式顺序长度）。</summary>
        UInt32 OrderCount = 0;
        /// <summary>乐器数。</summary>
        UInt32 InstrumentCount = 0;
        /// <summary>样本数。</summary>
        UInt32 SampleCount = 0;
        /// <summary>模式数。</summary>
        UInt32 PatternCount = 0;
        /// <summary>初始速度（tick 数）。</summary>
        UInt32 InitialSpeed = 0;
        /// <summary>初始节拍（BPM）。</summary>
        UInt32 InitialTempo = 0;
    };

    /// <summary>IT 模块头部解析器。</summary>
    /// <remarks>
    /// 头部以 "IMPM" 开头，偏移 4 起是 26 字节歌曲名；偏移 30 起为订单/乐器/样本/
    /// 模式数量（各 16 位小端），偏移 48 起为全局音量、混音音量、初始速度、初始节拍。
    /// 本类要求至少 56 字节以覆盖到消息长度字段。
    /// </remarks>
    class ItModule final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ItModule() = delete;

        /// <summary>解析模块头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>IMPM 标识命中且长度足够返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ItModuleInfo& info)
        {
            info = ItModuleInfo();
            if (!HasSignature(data, length) || length < 56) { return false; }
            String name;
            for (SizeType index = 4; index < 30; ++index)
            {
                if (data[index] == 0) { break; }
                name.PushBack(static_cast<char>(data[index]));
            }
            info.SongName = std::move(name);
            info.OrderCount = Read16(data + 32);
            info.InstrumentCount = Read16(data + 34);
            info.SampleCount = Read16(data + 36);
            info.PatternCount = Read16(data + 38);
            info.InitialSpeed = data[50];
            info.InitialTempo = data[51];
            return true;
        }

        /// <summary>判断缓冲是否以 IMPM 标识开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>标识匹配返回 true。</returns>
        [[nodiscard]] static bool HasSignature(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == 'I' && data[1] == 'M' && data[2] == 'P' && data[3] == 'M';
        }

        /// <summary>判断头部是否带内嵌消息。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>消息长度字段非 0 返回 true。</returns>
        [[nodiscard]] static bool HasMessage(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 56) { return false; }
            return Read16(data + 54) != 0;
        }

    private:
        /// <summary>读取小端 16 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read16(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8);
        }
    };
}
#endif  // ASL_FORMATS_ITMODULE_H
