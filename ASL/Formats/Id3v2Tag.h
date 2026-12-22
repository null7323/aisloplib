// ASL/Formats/Id3v2Tag.h
// ID3v2 标签头与文本帧
#ifndef ASL_FORMATS_ID3V2TAG_H
#define ASL_FORMATS_ID3V2TAG_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ID3v2 文本帧。</summary>
    struct Id3v2Frame
    {
        /// <summary>四字符帧 ID（如 TIT2）。</summary>
        String Id;
        /// <summary>解码后的文本。</summary>
        String Text;
    };

    /// <summary>ID3v2 标签摘要。</summary>
    struct Id3v2Tag
    {
        /// <summary>主版本号（2、3、4）。</summary>
        UInt8 MajorVersion = 0;
        /// <summary>修订号。</summary>
        UInt8 Revision = 0;
        /// <summary>标签长度（不含 10 字节头）。</summary>
        SizeType PayloadSize = 0;
        /// <summary>文本帧列表。</summary>
        Collections::List<Id3v2Frame> Frames;
    };

    /// <summary>ID3v2 标签解析器。</summary>
    /// <remarks>
    /// 标签头用 10 字节：标识、版本、标志、4 字节同步安全长度（每字节只用 7 位）。
    /// 帧头在 v2.3 是 4 字节大端长度，v2.4 起改为同步安全长度。
    /// 文本帧首字节是编码方式，这里只解码 0（ISO-8859-1）与 3（UTF-8），
    /// 其余编码按字节原样保存，避免引入编码依赖。
    /// </remarks>
    class Id3v2TagParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Id3v2TagParser() = delete;
        /// <summary>解析 ID3v2 标签。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="tag">输出标签。</param>
        /// <returns>解析出的文本帧个数；不是 ID3v2 返回 0。</returns>
        static SizeType Parse(const Byte* data, SizeType length, Id3v2Tag& tag)
        {
            Id3v2Tag result;
            if (data == nullptr || length < 10) { return 0; }
            if (data[0] != 'I' || data[1] != 'D' || data[2] != '3') { return 0; }
            result.MajorVersion = data[3];
            result.Revision = data[4];
            result.PayloadSize = SyncSafe(data + 6);
            const SizeType limit = 10 + result.PayloadSize < length ? 10 + result.PayloadSize
                                                                   : length;
            SizeType cursor = 10;
            while (cursor + 10 <= limit)
            {
                if (data[cursor] == 0) { break; }
                String frameId;
                for (SizeType index = 0; index < 4; ++index)
                {
                    const Byte value = data[cursor + index];
                    if (value < 0x20 || value > 0x7E) { frameId.Clear(); break; }
                    frameId.PushBack(static_cast<char>(value));
                }
                if (frameId.Length() != 4) { break; }
                SizeType frameSize = 0;
                if (result.MajorVersion >= 4)
                {
                    frameSize = SyncSafe(data + cursor + 4);
                }
                else
                {
                    frameSize = (static_cast<SizeType>(data[cursor + 4]) << 24) |
                                (static_cast<SizeType>(data[cursor + 5]) << 16) |
                                (static_cast<SizeType>(data[cursor + 6]) << 8) |
                                static_cast<SizeType>(data[cursor + 7]);
                }
                if (frameSize == 0 || cursor + 10 + frameSize > limit) { break; }
                if (frameId[0] == 'T')
                {
                    Id3v2Frame frame;
                    frame.Id = frameId;
                    const Byte* payload = data + cursor + 10;
                    const SizeType textStart = payload[0] == 1 || payload[0] == 2 ? 2 : 1;
                    for (SizeType index = textStart; index < frameSize; ++index)
                    {
                        const Byte value = payload[index];
                        if (value == 0) { break; }
                        frame.Text.PushBack(static_cast<char>(value));
                    }
                    result.Frames.PushBack(std::move(frame));
                }
                cursor += 10 + frameSize;
            }
            tag = std::move(result);
            return tag.Frames.Count();
        }
        /// <summary>按帧 ID 取文本。</summary>
        /// <param name="tag">标签。</param>
        /// <param name="frameId">帧 ID。</param>
        /// <returns>文本；缺失返回空串。</returns>
        [[nodiscard]] static String TextOf(const Id3v2Tag& tag, StringView frameId)
        {
            for (SizeType index = 0; index < tag.Frames.Count(); ++index)
            {
                if (tag.Frames[index].Id == String(frameId)) { return tag.Frames[index].Text; }
            }
            return String();
        }
    private:
        /// <summary>读取同步安全整数（7 位一字节）。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static SizeType SyncSafe(const Byte* data) noexcept
        {
            return (static_cast<SizeType>(data[0] & 0x7F) << 21) |
                   (static_cast<SizeType>(data[1] & 0x7F) << 14) |
                   (static_cast<SizeType>(data[2] & 0x7F) << 7) |
                   static_cast<SizeType>(data[3] & 0x7F);
        }
    };
}
#endif  // ASL_FORMATS_ID3V2TAG_H
