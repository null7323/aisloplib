// ASL/Serialization/TlvEncode.h
// 单字节长度 TLV 编解码
#ifndef ASL_SERIALIZATION_TLVENCODE_H
#define ASL_SERIALIZATION_TLVENCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>单字节长度 TLV 编解码工具。</summary>
    class TlvEncode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TlvEncode() = delete;
        /// <summary>写入 tag + 单字节长度 + 值的 TLV 记录。</summary>
        /// <param name="tag">标签字节。</param>
        /// <param name="value">值文本。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <returns>写入的字节数；值超过 255 字节返回 0。</returns>
        static SizeType Write(UInt8 tag, StringView value, String& output)
        {
            if (value.Length() > 255) { return 0; }
            output.PushBack(static_cast<char>(tag));
            output.PushBack(static_cast<char>(value.Length()));
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i) { output.PushBack(value[i]); }
            return value.Length() + 2;
        }
        /// <summary>从缓冲区读取一条 TLV 记录。</summary>
        /// <param name="data">输入字节视图。</param>
        /// <param name="tag">输出标签字节。</param>
        /// <param name="value">输出值视图。</param>
        /// <returns>记录完整返回 true。</returns>
        [[nodiscard]] static bool TryRead(StringView data, UInt8& tag, StringView& value)
        {
            if (data.Length() < 2) { return false; }
            const SizeType len = static_cast<UInt8>(data[1]);
            if (data.Length() < len + 2) { return false; }
            tag = static_cast<UInt8>(data[0]);
            value = data.SubView(2, len);
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_TLVENCODE_H
