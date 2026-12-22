// ASL/Formats/XmModule.h
// FastTracker 2 XM 模块头
#ifndef ASL_FORMATS_XMMODULE_H
#define ASL_FORMATS_XMMODULE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>XM 模块头摘要。</summary>
    struct XmModule
    {
        /// <summary>模块名（20 字节）。</summary>
        String Name;
        /// <summary>跟踪器名（20 字节）。</summary>
        String Tracker;
        /// <summary>格式版本（0x0104 等）。</summary>
        UInt16 Version = 0;
        /// <summary>歌曲长度（订单表条目数）。</summary>
        UInt16 SongLength = 0;
        /// <summary>声道数。</summary>
        UInt16 ChannelCount = 0;
        /// <summary>模式个数。</summary>
        UInt16 PatternCount = 0;
        /// <summary>乐器个数。</summary>
        UInt16 InstrumentCount = 0;
        /// <summary>初始速度。</summary>
        UInt16 InitialSpeed = 0;
        /// <summary>初始节拍（BPM）。</summary>
        UInt16 InitialTempo = 0;
        /// <summary>是否命中扩展模块标识。</summary>
        bool HasMagic = false;
    };

    /// <summary>XM 模块头解析器。</summary>
    /// <remarks>
    /// 文件以 17 字节的 "Extended Module: " 标识开头，随后是 20 字节模块名、
    /// 0x1A 分隔符、20 字节跟踪器名，再之后是小端字段。
    /// 头部长度字段（偏移 60）在规范里固定为 276，但读取时仍以实际字段为准。
    /// </remarks>
    class XmModuleParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XmModuleParser() = delete;
        /// <summary>解析模块头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="module">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, XmModule& module)
        {
            if (data == nullptr || length < 80) { return false; }
            const char magic[] = "Extended Module: ";
            for (SizeType index = 0; index < 17; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            XmModule result;
            result.HasMagic = true;
            for (SizeType index = 17; index < 37; ++index)
            {
                if (data[index] == 0) { break; }
                result.Name.PushBack(static_cast<char>(data[index]));
            }
            for (SizeType index = 38; index < 58; ++index)
            {
                if (data[index] == 0) { break; }
                result.Tracker.PushBack(static_cast<char>(data[index]));
            }
            result.Version = ReadUInt16(data + 58);
            result.SongLength = ReadUInt16(data + 64);
            result.ChannelCount = ReadUInt16(data + 68);
            result.PatternCount = ReadUInt16(data + 70);
            result.InstrumentCount = ReadUInt16(data + 72);
            result.InitialSpeed = ReadUInt16(data + 76);
            result.InitialTempo = ReadUInt16(data + 78);
            module = std::move(result);
            return true;
        }
        /// <summary>判断是否为新版（1.04 及以上）格式。</summary>
        /// <param name="module">头信息。</param>
        /// <returns>版本不低于 0x0104 返回 true。</returns>
        [[nodiscard]] static bool IsModernVersion(const XmModule& module) noexcept
        {
            return module.Version >= 0x0104u;
        }
    private:
        /// <summary>读取小端 16 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       (static_cast<UInt16>(data[1]) << 8));
        }
    };
}
#endif  // ASL_FORMATS_XMMODULE_H
