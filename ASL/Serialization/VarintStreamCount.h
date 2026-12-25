// ASL/Serialization/VarintStreamCount.h
// 变长流条目计数
#ifndef ASL_SERIALIZATION_VARINTSTREAMCOUNT_H
#define ASL_SERIALIZATION_VARINTSTREAMCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>变长流条目计数。</summary>
    class VarintStreamCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintStreamCount() = delete;
        /// <summary>统计完整 LEB128 变长条目数。</summary>
        /// <param name="data">输入字节流。</param>
        /// <param name="length">字节数。</param>
        /// <returns>完整条目数。</returns>
        [[nodiscard]] static SizeType Count(const UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr) { return 0; }
                SizeType count = 0, i = 0;
                while (i < length)
                {
                    SizeType bytes = 0;
                    while (i < length && bytes < 10)
                    {
                        const UInt8 b = data[i++];
                        ++bytes;
                        if ((b & 0x80u) == 0) { ++count; break; }
                    }
                    if (bytes == 10 && (data[i - 1] & 0x80u) != 0) { break; }
                }
                return count;
        }
        /// <summary>判定字节流是否以完整变长条目结尾。</summary>
        /// <param name="data">输入字节流。</param>
        /// <param name="length">字节数。</param>
        /// <returns>完整结束返回 true。</returns>
        [[nodiscard]] static bool IsTerminated(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return true; } return (data[length - 1] & 0x80u) == 0;
        }
        /// <summary>首条目的字节长度；不完整返回 0。</summary>
        /// <param name="data">输入字节流。</param>
        /// <param name="length">字节数。</param>
        /// <returns>条目字节数。</returns>
        [[nodiscard]] static SizeType FirstSize(const UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                for (SizeType i = 0; i < length && i < 10; ++i)
                {
                    if ((data[i] & 0x80u) == 0) { return i + 1; }
                }
                return 0;
        }
        /// <summary>跳过前 index 个条目后返回偏移；不足返回 length。</summary>
        /// <param name="data">输入字节流。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">跳过条目数。</param>
        /// <returns>偏移下标。</returns>
        [[nodiscard]] static SizeType Skip(const UInt8* data, SizeType length, SizeType index) noexcept
        {
                if (data == nullptr) { return 0; }
                SizeType pos = 0;
                for (SizeType n = 0; n < index; ++n)
                {
                    const SizeType size = FirstSize(data + pos, length - pos);
                    if (size == 0) { return length; }
                    pos += size;
                }
                return pos;
        }
    };
}
#endif  // ASL_SERIALIZATION_VARINTSTREAMCOUNT_H
