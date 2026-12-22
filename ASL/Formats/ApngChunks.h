// ASL/Formats/ApngChunks.h
// APNG 动画块
#ifndef ASL_FORMATS_APNGCHUNKS_H
#define ASL_FORMATS_APNGCHUNKS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
namespace ASL::Formats
{
    /// <summary>APNG acTL 与 fcTL 摘要。</summary>
    struct ApngInfo
    {
        /// <summary>是否找到 acTL 块。</summary>
        bool HasAnimationControl = false;
        /// <summary>动画帧数。</summary>
        UInt32 FrameCount = 0;
        /// <summary>循环次数（0 表示无限）。</summary>
        UInt32 NumPlays = 0;
        /// <summary>帧控制块数量。</summary>
        SizeType FrameControlCount = 0;
    };

    /// <summary>APNG 块解析器。</summary>
    class ApngChunks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ApngChunks() = delete;
        /// <summary>扫描 PNG 块中的 APNG 相关块。</summary>
        /// <param name="data">PNG 数据（自签名起）。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>是 PNG 返回 true。</returns>
        static bool Scan(const Byte* data, SizeType count, ApngInfo& info) noexcept
        {
            info = ApngInfo();
            if (data == nullptr || count < 8) { return false; }
            static const Byte kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != kSignature[index]) { return false; }
            }
            SizeType offset = 8;
            while (offset + 8 <= count)
            {
                const UInt32 length = ReadBigEndian32(data + offset);
                if (offset + 12ull + length > count) { break; }
                const Byte* type = data + offset + 4;
                if (MatchType(type, 'a', 'c', 'T', 'L') && length >= 8)
                {
                    info.HasAnimationControl = true;
                    info.FrameCount = ReadBigEndian32(data + offset + 8);
                    info.NumPlays = ReadBigEndian32(data + offset + 12);
                }
                else if (MatchType(type, 'f', 'c', 'T', 'L'))
                {
                    ++info.FrameControlCount;
                }
                offset += 12 + static_cast<SizeType>(length);
            }
            return true;
        }
        /// <summary>是否含动画控制块。</summary>
        /// <param name="info">摘要。</param>
        /// <returns>含 acTL 返回 true。</returns>
        [[nodiscard]] static bool IsAnimated(const ApngInfo& info) noexcept
        {
            return info.HasAnimationControl && info.FrameCount > 0;
        }
    private:
        /// <summary>四字符类型比较。</summary>
        /// <param name="type">类型指针。</param>
        /// <param name="a">第 1 字符。</param>
        /// <param name="b">第 2 字符。</param>
        /// <param name="c">第 3 字符。</param>
        /// <param name="d">第 4 字符。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchType(const Byte* type, char a, char b, char c, char d) noexcept
        {
            return type[0] == static_cast<Byte>(a) && type[1] == static_cast<Byte>(b)
                && type[2] == static_cast<Byte>(c) && type[3] == static_cast<Byte>(d);
        }
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
    };
}
#endif  // ASL_FORMATS_APNGCHUNKS_H
