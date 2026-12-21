// ============================================================================
//  ASL/Serialization/BinaryRecordFast.h
//  长度前缀记录帧：UInt32 小端帧长与 UInt16 小端字段读取
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  二进制 RPC、日志块与自定义容器常用 [UInt32 长度][负载] 帧结构，负载
//  内再用 [UInt16 长度][字段] 表达字段。逐字节拼长度容易出错；本文件
//  集中实现小端长度读写、边界检查与完整帧跳过，任何错误都不改游标。
// ============================================================================
#ifndef ASL_SERIALIZATION_BINARYRECORDFAST_H
#define ASL_SERIALIZATION_BINARYRECORDFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>长度前缀二进制记录与字段解析工具。</summary>
    class BinaryRecordFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinaryRecordFast() = delete;

        /// <summary>写出一条 [UInt32 长度][负载] 记录。</summary>
        /// <param name="payload">负载视图。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数（4 + 负载长度）。</returns>
        [[nodiscard]] static SizeType BuildFrame(StringView payload,
                                                   String& output)
        {
            output.Clear();
            const UInt32 size = static_cast<UInt32>(payload.Length());
            output.Reserve(4 + payload.Length());
            output.PushBack(static_cast<char>(size & 0xFFu));
            output.PushBack(static_cast<char>((size >> 8) & 0xFFu));
            output.PushBack(static_cast<char>((size >> 16) & 0xFFu));
            output.PushBack(static_cast<char>((size >> 24) & 0xFFu));
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                output.PushBack(payload[i]);
            }
            return output.Length();
        }

        /// <summary>跳过当前完整记录帧。</summary>
        /// <param name="data">字节流。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="offset">读写偏移，成功时推进到下一帧。</param>
        /// <param name="payloadLength">成功时写入负载长度。</param>
        /// <returns>头部与负载均完整返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool SkipRecord(const UInt8* data, SizeType length,
                                               SizeType& offset,
                                               SizeType& payloadLength) noexcept
        {
            if (data == nullptr || length - offset < 4 || offset > length)
            {
                return false;
            }
            const UInt32 size = ReadUInt32(data + offset);
            const SizeType remaining = length - offset - 4;
            if (static_cast<SizeType>(size) > remaining) { return false; }
            payloadLength = static_cast<SizeType>(size);
            offset += 4 + payloadLength;
            return true;
        }

        /// <summary>统计从开头连续可解析的完整帧数。</summary>
        /// <param name="data">字节流。</param>
        /// <param name="length">可用字节数。</param>
        /// <returns>完整帧数量。</returns>
        [[nodiscard]] static SizeType CountRecords(const UInt8* data,
                                                     SizeType length) noexcept
        {
            SizeType offset = 0;
            SizeType payloadLength = 0;
            SizeType count = 0;
            while (SkipRecord(data, length, offset, payloadLength)) { ++count; }
            return count;
        }

        /// <summary>从记录负载中读取一个 UInt16 长度前缀字段。</summary>
        /// <param name="payload">负载字节。</param>
        /// <param name="payloadLength">负载长度。</param>
        /// <param name="offset">读写偏移，成功时推进到下一字段。</param>
        /// <param name="field">成功时写入字段视图。</param>
        /// <returns>头部与字段完整返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool ReadField(const UInt8* payload,
                                              SizeType payloadLength,
                                              SizeType& offset,
                                              StringView& field) noexcept
        {
            if (payload == nullptr || offset > payloadLength ||
                payloadLength - offset < 2)
            {
                return false;
            }
            const UInt32 size = static_cast<UInt32>(payload[offset]) |
                                (static_cast<UInt32>(payload[offset + 1]) << 8);
            const SizeType remaining = payloadLength - offset - 2;
            if (static_cast<SizeType>(size) > remaining) { return false; }
            field = StringView(reinterpret_cast<const char*>(payload + offset + 2),
                               static_cast<SizeType>(size));
            offset += 2 + static_cast<SizeType>(size);
            return true;
        }

    private:
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* p) noexcept
        {
            return static_cast<UInt32>(p[0]) |
                   (static_cast<UInt32>(p[1]) << 8) |
                   (static_cast<UInt32>(p[2]) << 16) |
                   (static_cast<UInt32>(p[3]) << 24);
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_BINARYRECORDFAST_H
