// ASL/Formats/GzipHeader.h
// gzip 成员头
#ifndef ASL_FORMATS_GZIPHEADER_H
#define ASL_FORMATS_GZIPHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>gzip 成员头摘要。</summary>
    struct GzipHeader
    {
        /// <summary>压缩方法（8 表示 deflate）。</summary>
        UInt8 CompressionMethod = 0;
        /// <summary>标志字节。</summary>
        UInt8 Flags = 0;
        /// <summary>修改时间（Unix 秒）。</summary>
        UInt32 ModifiedTime = 0;
        /// <summary>操作系统标识。</summary>
        UInt8 OperatingSystem = 0;
        /// <summary>原始文件名（FNAME 标志存在时）。</summary>
        String OriginalName;
        /// <summary>注释（FCOMMENT 标志存在时）。</summary>
        String Comment;
        /// <summary>头总长度（含各可选字段）。</summary>
        SizeType HeaderSize = 0;
        /// <summary>是否带头校验（FHCRC）。</summary>
        bool HasHeaderCrc = false;
    };

    /// <summary>gzip 头解析器。</summary>
    /// <remarks>
    /// 固定 10 字节之后按标志位依次出现 FEXTRA（带长度，可跳过）、FNAME、
    /// FCOMMENT（NUL 结尾）与 FHCRC（2 字节）。必须按这个顺序逐个消费，
    /// 否则后续字段会错位；返回值给出头长，调用方从这里开始解 deflate 数据。
    /// </remarks>
    class GzipHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GzipHeaderParser() = delete;
        /// <summary>解析 gzip 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, GzipHeader& header)
        {
            if (data == nullptr || length < 10) { return false; }
            if (data[0] != 0x1F || data[1] != 0x8B || data[2] != 8) { return false; }
            GzipHeader result;
            result.Flags = data[3];
            result.ModifiedTime = static_cast<UInt32>(data[4]) |
                                  (static_cast<UInt32>(data[5]) << 8) |
                                  (static_cast<UInt32>(data[6]) << 16) |
                                  (static_cast<UInt32>(data[7]) << 24);
            result.OperatingSystem = data[9];
            SizeType cursor = 10;
            if ((result.Flags & 0x04u) != 0)
            {
                if (cursor + 2 > length) { return false; }
                const SizeType extraLength = static_cast<SizeType>(data[cursor]) |
                                             (static_cast<SizeType>(data[cursor + 1]) << 8);
                cursor += 2 + extraLength;
            }
            if ((result.Flags & 0x08u) != 0)
            {
                while (cursor < length && data[cursor] != 0)
                {
                    result.OriginalName.PushBack(static_cast<char>(data[cursor]));
                    ++cursor;
                }
                ++cursor;
            }
            if ((result.Flags & 0x10u) != 0)
            {
                while (cursor < length && data[cursor] != 0)
                {
                    result.Comment.PushBack(static_cast<char>(data[cursor]));
                    ++cursor;
                }
                ++cursor;
            }
            if ((result.Flags & 0x02u) != 0)
            {
                result.HasHeaderCrc = true;
                cursor += 2;
            }
            if (cursor > length) { return false; }
            result.CompressionMethod = 8;
            result.HeaderSize = cursor;
            header = std::move(result);
            return true;
        }
        /// <summary>判断标志位是否置位。</summary>
        /// <param name="header">头信息。</param>
        /// <param name="flag">标志位。</param>
        /// <returns>置位返回 true。</returns>
        [[nodiscard]] static bool HasFlag(const GzipHeader& header, UInt8 flag) noexcept
        {
            return (header.Flags & flag) != 0;
        }
    };
}
#endif  // ASL_FORMATS_GZIPHEADER_H
