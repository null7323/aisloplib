// ============================================================================
//  ASL/Buffers/ByteReaderFast.h
//  定宽整数与字节切片顺序读取：单游标、大小端、失败不推进
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解析二进制头时，逐字段检查剩余长度并移位拼接样板代码多且易漏判；
//  一旦失败却已经推进游标，会让错误恢复和后续诊断失准。本文件提供
//  单游标读取器：先检查剩余字节数，足量才读取并推进偏移，任何截断都
//  保持游标与输出参数不变，便于外层直接返回解析失败。
// ============================================================================
#ifndef ASL_BUFFERS_BYTEREADERFAST_H
#define ASL_BUFFERS_BYTEREADERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Buffers
{
    /// <summary>顺序读取定宽整数的边界安全游标。</summary>
    class ByteReaderFast final
    {
    public:
        /// <summary>读取状态：源字节视图与当前偏移。</summary>
        struct Cursor
        {
            /// <summary>待读取的完整字节缓冲。</summary>
            StringView Source;
            /// <summary>下一个待读字节偏移。</summary>
            SizeType Offset = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        ByteReaderFast() = delete;

        /// <summary>创建指向缓冲起点的读取游标。</summary>
        /// <param name="source">源字节缓冲。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView source) noexcept
        {
            return Cursor{source, 0};
        }

        /// <summary>剩余未读字节数。</summary>
        /// <param name="cursor">读取游标。</param>
        /// <returns>Source.Length() - Offset（Offset 超界时为 0）。</returns>
        [[nodiscard]] static SizeType Remaining(const Cursor& cursor) noexcept
        {
            return cursor.Offset >= cursor.Source.Length()
                       ? 0
                       : cursor.Source.Length() - cursor.Offset;
        }

        /// <summary>读取 1 字节。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU8(Cursor& cursor, UInt8& value) noexcept
        {
            if (Remaining(cursor) < 1) { return false; }
            value = static_cast<UInt8>(cursor.Source[cursor.Offset]);
            ++cursor.Offset;
            return true;
        }

        /// <summary>读取小端 16 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU16LE(Cursor& cursor, UInt16& value) noexcept
        {
            if (Remaining(cursor) < 2) { return false; }
            const unsigned char b0 = static_cast<unsigned char>(cursor.Source[cursor.Offset]);
            const unsigned char b1 = static_cast<unsigned char>(cursor.Source[cursor.Offset + 1]);
            value = static_cast<UInt16>(b0 | (static_cast<UInt16>(b1) << 8));
            cursor.Offset += 2;
            return true;
        }

        /// <summary>读取大端 16 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU16BE(Cursor& cursor, UInt16& value) noexcept
        {
            if (Remaining(cursor) < 2) { return false; }
            const unsigned char b0 = static_cast<unsigned char>(cursor.Source[cursor.Offset]);
            const unsigned char b1 = static_cast<unsigned char>(cursor.Source[cursor.Offset + 1]);
            value = static_cast<UInt16>((static_cast<UInt16>(b0) << 8) | b1);
            cursor.Offset += 2;
            return true;
        }

        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU32LE(Cursor& cursor, UInt32& value) noexcept
        {
            if (Remaining(cursor) < 4) { return false; }
            UInt32 result = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                result |= static_cast<UInt32>(
                              static_cast<unsigned char>(cursor.Source[cursor.Offset + i]))
                          << (i * 8);
            }
            value = result;
            cursor.Offset += 4;
            return true;
        }

        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU32BE(Cursor& cursor, UInt32& value) noexcept
        {
            if (Remaining(cursor) < 4) { return false; }
            UInt32 result = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                result = (result << 8) | static_cast<UInt32>(
                                             static_cast<unsigned char>(cursor.Source[cursor.Offset + i]));
            }
            value = result;
            cursor.Offset += 4;
            return true;
        }

        /// <summary>读取小端 64 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU64LE(Cursor& cursor, UInt64& value) noexcept
        {
            if (Remaining(cursor) < 8) { return false; }
            UInt64 result = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                result |= static_cast<UInt64>(
                              static_cast<unsigned char>(cursor.Source[cursor.Offset + i]))
                          << (i * 8);
            }
            value = result;
            cursor.Offset += 8;
            return true;
        }

        /// <summary>读取大端 64 位整数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="value">成功时写入值；失败保持不变。</param>
        /// <returns>成功返回 true；剩余不足返回 false。</returns>
        static bool ReadU64BE(Cursor& cursor, UInt64& value) noexcept
        {
            if (Remaining(cursor) < 8) { return false; }
            UInt64 result = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                result = (result << 8) | static_cast<UInt64>(
                                             static_cast<unsigned char>(cursor.Source[cursor.Offset + i]));
            }
            value = result;
            cursor.Offset += 8;
            return true;
        }

        /// <summary>读取原始字节切片视图。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="count">要读取的字节数。</param>
        /// <param name="bytes">成功时写入切片视图；失败保持不变。</param>
        /// <returns>剩余字节足够返回 true。</returns>
        static bool ReadBytes(Cursor& cursor, SizeType count,
                              StringView& bytes) noexcept
        {
            if (Remaining(cursor) < count) { return false; }
            bytes = cursor.Source.SubView(cursor.Offset, count);
            cursor.Offset += count;
            return true;
        }

        /// <summary>跳过指定字节数。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="count">要跳过的字节数。</param>
        /// <returns>剩余字节足够并完成推进返回 true；否则游标不变。</returns>
        static bool Skip(Cursor& cursor, SizeType count) noexcept
        {
            if (Remaining(cursor) < count) { return false; }
            cursor.Offset += count;
            return true;
        }
    };
}  // namespace ASL::Buffers

#endif  // ASL_BUFFERS_BYTEREADERFAST_H
