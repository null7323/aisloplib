// ASL/Formats/JxlCodestream.h
// JPEG XL 码流头
#ifndef ASL_FORMATS_JXLCODESTREAM_H
#define ASL_FORMATS_JXLCODESTREAM_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>JPEG XL 码流信息。</summary>
    struct JxlCodestreamInfo
    {
        /// <summary>是否为容器（盒式）格式。</summary>
        bool IsContainer = false;
        /// <summary>位宽（1-32）。</summary>
        UInt32 BitsPerSample = 0;
        /// <summary>高度（行数）。</summary>
        UInt32 Height = 0;
        /// <summary>宽度（列数）。</summary>
        UInt32 Width = 0;
        /// <summary>是否为灰度。</summary>
        bool Grayscale = false;
        /// <summary>码流头长度。</summary>
        SizeType HeaderSize = 0;
    };

    /// <summary>JPEG XL 码流头解析器（仅解析签名与尺寸字段）。</summary>
    class JxlCodestream final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JxlCodestream() = delete;
        /// <summary>解析码流头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>签名匹配且尺寸可读返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, JxlCodestreamInfo& info) noexcept
        {
            info = JxlCodestreamInfo();
            if (data == nullptr || count < 8) { return false; }
            if (data[0] == 0x00 && data[1] == 0x00 && data[2] == 0x00 && data[3] == 0x0C
                && data[4] == 'J' && data[5] == 'X' && data[6] == 'L' && data[7] == ' ')
            {
                info.IsContainer = true;
                return true;
            }
            // 裸码流签名：0xFF 0x0A。
            if (!(data[0] == 0xFF && data[1] == 0x0A)) { return false; }
            SizeType offset = 2;
            BitReader reader(data, count, offset);
            const bool allDefault = reader.ReadBits(1) != 0;
            if (allDefault)
            {
                info.BitsPerSample = 8;
                info.Width = 8;
                info.Height = 8;
                info.HeaderSize = reader.Consumed();
                return true;
            }
            const UInt32 bitsPerSample = reader.ReadBits(3) + 1;
            const UInt32 height = static_cast<UInt32>(reader.ReadBits(9) + 1) * 8;
            const UInt32 ratio = reader.ReadBits(3);
            UInt32 width = 0;
            switch (ratio)
            {
            case 0: width = height; break;
            case 1: width = height * 12 / 10; break;
            case 2: width = height * 4 / 3; break;
            case 3: width = height * 3 / 2; break;
            case 4: width = height * 16 / 9; break;
            case 5: width = height * 5 / 4; break;
            case 6: width = height * 2; break;
            default: width = static_cast<UInt32>(reader.ReadBits(9) + 1) * 8; break;
            }
            info.BitsPerSample = bitsPerSample;
            info.Height = height;
            info.Width = width;
            info.Grayscale = reader.ReadBits(1) == 0;
            info.HeaderSize = reader.Consumed();
            return true;
        }
    private:
        /// <summary>最小位读取器。</summary>
        class BitReader
        {
        public:
            /// <summary>构造读取器。</summary>
            /// <param name="data">数据。</param>
            /// <param name="count">字节数。</param>
            /// <param name="offset">起始字节偏移。</param>
            BitReader(const Byte* data, SizeType count, SizeType offset) noexcept
                : bytes_(data), size_(count), byteOffset_(offset)
            {}
            /// <summary>读取若干位（最多 32）。</summary>
            /// <param name="count">位数。</param>
            /// <returns>读到的值；越界补 0。</returns>
            UInt32 ReadBits(UInt32 count) noexcept
            {
                UInt32 value = 0;
                for (UInt32 i = 0; i < count; ++i)
                {
                    value <<= 1;
                    if (byteOffset_ < size_)
                    {
                        const Byte current = bytes_[byteOffset_];
                        value |= static_cast<UInt32>((current >> (7 - bitOffset_)) & 1u);
                    }
                    if (++bitOffset_ == 8)
                    {
                        bitOffset_ = 0;
                        ++byteOffset_;
                    }
                }
                return value;
            }
            /// <summary>已消耗的字节数。</summary>
            /// <returns>字节数。</returns>
            [[nodiscard]] SizeType Consumed() const noexcept { return byteOffset_; }
        private:
            const Byte* bytes_;
            SizeType size_;
            SizeType byteOffset_;
            UInt32 bitOffset_ = 0;
        };
    };
}
#endif  // ASL_FORMATS_JXLCODESTREAM_H
