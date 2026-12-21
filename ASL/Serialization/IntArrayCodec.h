// ASL/Serialization/IntArrayCodec.h
// Int32 数组小端序编码与解码
#ifndef ASL_SERIALIZATION_INTARRAYCODEC_H
#define ASL_SERIALIZATION_INTARRAYCODEC_H
#include "../Core/Types.h"
#include "../Collections/List.h"
namespace ASL::Serialization
{
    /// <summary>Int32 小端数组编解码工具。</summary>
    class IntArrayCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IntArrayCodec() = delete;
        /// <summary>编码为 4*count 字节小端序列。</summary>
        /// <param name="values">整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出字节列表（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Encode(const Int32* values, SizeType count, Collections::List<UInt8>& output)
        {
            output.Clear();
            if (values == nullptr || count == 0) { return 0; }
            output.Reserve(count * 4);
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 v = static_cast<UInt32>(values[i]);
                output.PushBack(static_cast<UInt8>(v & 0xFFu));
                output.PushBack(static_cast<UInt8>((v >> 8) & 0xFFu));
                output.PushBack(static_cast<UInt8>((v >> 16) & 0xFFu));
                output.PushBack(static_cast<UInt8>((v >> 24) & 0xFFu));
            }
            return output.Count();
        }
        /// <summary>解码小端字节序列为 Int32 列表。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="length">字节数（须为 4 的倍数）。</param>
        /// <param name="output">输出列表（失败时清空）。</param>
        /// <returns>长度合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType length, Collections::List<Int32>& output)
        {
            output.Clear();
            if ((length % 4) != 0 || (length != 0 && data == nullptr)) { return false; }
            output.Reserve(length / 4);
            for (SizeType i = 0; i < length; i += 4)
            {
                const UInt32 v = static_cast<UInt32>(data[i]) |
                                 (static_cast<UInt32>(data[i + 1]) << 8) |
                                 (static_cast<UInt32>(data[i + 2]) << 16) |
                                 (static_cast<UInt32>(data[i + 3]) << 24);
                output.PushBack(static_cast<Int32>(v));
            }
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_INTARRAYCODEC_H
