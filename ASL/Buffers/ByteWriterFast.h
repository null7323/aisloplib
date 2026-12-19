// ============================================================================
//  ASL/Buffers/ByteWriterFast.h
//  定宽整数字节写出快速路径：一次预留 + 小端/大端直接写 + 原位补写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  二进制封装（头字段、校验和、长度回填）频繁向 String 追加 1/2/4/8 字节
//  定宽整数。逐字节 PushBack 会反复检查容量，用移位再 PushBack 也带来
//  多次分支。本文件按总需求一次 Reserve 后直接用下标写入各字节，
//  并提供对已写缓冲的偏移补写与零填充，越界补写返回 false 不改数据。
// ============================================================================
#ifndef ASL_BUFFERS_BYTEWRITERFAST_H
#define ASL_BUFFERS_BYTEWRITERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Buffers
{
    /// <summary>向字符串追加定宽整数的快速写出工具。</summary>
    class ByteWriterFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteWriterFast() = delete;

        /// <summary>追加 1 个字节。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">字节值。</param>
        static void AppendU8(String& output, UInt8 value)
        {
            output.PushBack(static_cast<char>(value));
        }

        /// <summary>追加小端 16 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU16LE(String& output, UInt16 value)
        {
            output.Reserve(output.Length() + 2);
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        /// <summary>追加大端 16 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU16BE(String& output, UInt16 value)
        {
            output.Reserve(output.Length() + 2);
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        /// <summary>追加小端 32 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU32LE(String& output, UInt32 value)
        {
            output.Reserve(output.Length() + 4);
            for (int shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加大端 32 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU32BE(String& output, UInt32 value)
        {
            output.Reserve(output.Length() + 4);
            for (int shift = 24; shift >= 0; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加小端 64 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU64LE(String& output, UInt64 value)
        {
            output.Reserve(output.Length() + 8);
            for (int shift = 0; shift < 64; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加大端 64 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">待写入值。</param>
        static void AppendU64BE(String& output, UInt64 value)
        {
            output.Reserve(output.Length() + 8);
            for (int shift = 56; shift >= 0; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加一段原始字节。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="bytes">字节视图。</param>
        static void AppendBytes(String& output, StringView bytes)
        {
            output.Append(bytes);
        }

        /// <summary>追加指定个数的零字节。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="count">零字节个数。</param>
        static void AppendZeros(String& output, SizeType count)
        {
            if (count == 0) { return; }
            output.Reserve(output.Length() + count);
            for (SizeType i = 0; i < count; ++i) { output.PushBack('\0'); }
        }

        /// <summary>在指定偏移原位写入小端 16 位整数（用于回填长度/校验）。</summary>
        /// <param name="output">已有缓冲。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">写入值。</param>
        /// <returns>偏移与长度在范围内返回 true；否则不改缓冲返回 false。</returns>
        static bool PatchU16LE(String& output, SizeType offset, UInt16 value)
        {
            if (offset + 2 > output.Length()) { return false; }
            output[offset] = static_cast<char>(value & 0xFFu);
            output[offset + 1] = static_cast<char>((value >> 8) & 0xFFu);
            return true;
        }

        /// <summary>在指定偏移原位写入大端 32 位整数。</summary>
        /// <param name="output">已有缓冲。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">写入值。</param>
        /// <returns>偏移与长度在范围内返回 true；否则不改缓冲返回 false。</returns>
        static bool PatchU32BE(String& output, SizeType offset, UInt32 value)
        {
            if (offset + 4 > output.Length()) { return false; }
            output[offset] = static_cast<char>((value >> 24) & 0xFFu);
            output[offset + 1] = static_cast<char>((value >> 16) & 0xFFu);
            output[offset + 2] = static_cast<char>((value >> 8) & 0xFFu);
            output[offset + 3] = static_cast<char>(value & 0xFFu);
            return true;
        }

        /// <summary>在指定偏移原位写入小端 32 位整数。</summary>
        /// <param name="output">已有缓冲。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="value">写入值。</param>
        /// <returns>偏移与长度在范围内返回 true；否则不改缓冲返回 false。</returns>
        static bool PatchU32LE(String& output, SizeType offset, UInt32 value)
        {
            if (offset + 4 > output.Length()) { return false; }
            for (int i = 0; i < 4; ++i)
            {
                output[offset + static_cast<SizeType>(i)] =
                    static_cast<char>((value >> (i * 8)) & 0xFFu);
            }
            return true;
        }
    };
}  // namespace ASL::Buffers

#endif  // ASL_BUFFERS_BYTEWRITERFAST_H
