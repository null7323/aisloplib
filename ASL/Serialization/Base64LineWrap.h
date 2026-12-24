// ============================================================================
//  ASL/Serialization/Base64LineWrap.h
//  Base64 文本按行宽折行编码与容忍空白解码
// ============================================================================
#ifndef ASL_SERIALIZATION_BASE64LINEWRAP_H
#define ASL_SERIALIZATION_BASE64LINEWRAP_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Cryptography/Encoding.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>折行 Base64 编解码工具。</summary>
    class Base64LineWrap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64LineWrap() = delete;

        /// <summary>编码并按行宽插入换行符。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="width">每行字符数；0 表示不折行。</param>
        /// <param name="crlf">true 使用 CRLF，false 使用 LF。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Encode(const UInt8* data, SizeType length, String& output,
                               SizeType width = 76, bool crlf = true)
        {
            output.Clear();
            output.Reserve(length);
            const String encoded =
                Cryptography::Base64::Encode(data, length, false);
            if (encoded.IsEmpty() || width == 0)
            {
                output = encoded;
                return output.Length();
            }
            for (SizeType index = 0; index < encoded.Length(); ++index)
            {
                if (index != 0 && (index % width) == 0)
                {
                    if (crlf) { output.PushBack('\r'); }
                    output.PushBack('\n');
                }
                output.PushBack(encoded[index]);
            }
            return output.Length();
        }

        /// <summary>解码折行 Base64（忽略空白与填充）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出字节列表（失败时清空）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text,
                                          Collections::List<UInt8>& output)
        {
            return Cryptography::Base64::Decode(text, output);
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_BASE64LINEWRAP_H
