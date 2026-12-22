// ASL/Serialization/Utf8SequenceLength.h
// UTF-8 首字节序列长度判定
#ifndef ASL_SERIALIZATION_UTF8SEQUENCELENGTH_H
#define ASL_SERIALIZATION_UTF8SEQUENCELENGTH_H
#include "../Core/Types.h"
namespace ASL::Serialization
{
    /// <summary>UTF-8 序列长度与前缀合法性判定。</summary>
    /// <remarks>
    /// 用首字节的高位模式一次性判断长度：0xxxxxxx 为 1、110xxxxx 为 2、
    /// 1110xxxx 为 3、11110xxx 为 4；其余（含 10xxxxxx 连续字节与 5/6 字节旧式）
    /// 一律视为非法，避免逐字节分支。
    /// </remarks>
    class Utf8SequenceLength final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8SequenceLength() = delete;
        /// <summary>取首字节对应的序列长度。</summary>
        /// <param name="lead">首字节。</param>
        /// <returns>1-4；非法首字节返回 0。</returns>
        [[nodiscard]] static SizeType Of(Byte lead) noexcept
        {
            if (lead < 0x80) { return 1; }
            if ((lead & 0xE0) == 0xC0) { return 2; }
            if ((lead & 0xF0) == 0xE0) { return 3; }
            if ((lead & 0xF8) == 0xF0) { return 4; }
            return 0;
        }
        /// <summary>判断是否为连续字节（10xxxxxx）。</summary>
        /// <param name="value">字节。</param>
        /// <returns>是连续字节返回 true。</returns>
        [[nodiscard]] static bool IsContinuation(Byte value) noexcept
        {
            return (value & 0xC0) == 0x80;
        }
        /// <summary>判断缓冲在 offset 处是否构成一个完整合法的 UTF-8 序列。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>序列长度（1-4）；不完整或非法返回 0。</returns>
        [[nodiscard]] static SizeType ValidateAt(const Byte* data, SizeType count,
                                                 SizeType offset) noexcept
        {
            if (data == nullptr || offset >= count) { return 0; }
            const SizeType length = Of(data[offset]);
            if (length == 0 || offset + length > count) { return 0; }
            for (SizeType i = 1; i < length; ++i)
            {
                if (!IsContinuation(data[offset + i])) { return 0; }
            }
            return length;
        }
        /// <summary>统计字节流中的码点个数（不做完整校验）。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>首字节个数。</returns>
        [[nodiscard]] static SizeType CountCodePoints(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!IsContinuation(data[i])) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_SERIALIZATION_UTF8SEQUENCELENGTH_H
